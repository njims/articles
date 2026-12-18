// MM113 - NumberCreator
//
// Search backwards from T. Each step replaces a residual t with a smaller x
// satisfying t = x*d, x*d +/- a, or floor(x*d/a). The small operands can be
// made from the two inputs in any order consistent with their dependencies.
// Charge a new operand once and reuse it in later steps. When x is directly
// constructible, emit the operands first, then replay the steps in reverse.
// Refine tied programs by recomputing their dependencies and regrouping
// consecutive arithmetic steps. Only the three input numbers are needed.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>
#if defined(__APPLE__) && __has_include(<libproc.h>)
#include <libproc.h>
#include <sys/time.h>
#include <unistd.h>
#endif
using namespace std;
using u32 = uint32_t;
using u64 = uint64_t;
using Clock = chrono::steady_clock;
#ifndef TIME_MS
#define TIME_MS 1000
#endif

namespace {
// Spend 94% on the beam, up to 2% more on final rewrites and reserve
// the remainder for returning the best program. On macOS the first
// launch of a newly compiled executable can spend ~200 ms before main.
double availableTime() {
    double budget = 0.00094 * TIME_MS;
#if defined(__APPLE__) && __has_include(<libproc.h>)
    proc_bsdinfo info{};
    timeval now{};
    if (proc_pidinfo(getpid(), PROC_PIDTBSDINFO, 0, &info, sizeof(info)) == sizeof(info) &&
        gettimeofday(&now, nullptr) == 0) {
        double age = (double(now.tv_sec) - info.pbi_start_tvsec) +
                     (double(now.tv_usec) - info.pbi_start_tvusec) * 1e-6;
        budget -= max(0., age);
    }
#endif
    return max(.001, budget);
}
constexpr int MAXOPS = 160;
constexpr int MAXS = 48;
constexpr int MAXV = 2 * MAXS * (MAXS + 1) + 16;
constexpr u32 CAP = 1000000000;
// 100 decimal digits need 333 bits. One scaled reduction can temporarily
// add 30 bits, so a fixed 384-bit unsigned integer has room for both.
struct Number {
    u32 w[12] = {};
    int n = 1;
    Number() = default;
    Number(const string &s) {
        for (char ch : s) {
            u64 carry = ch - '0';
            for (int i = 0; i < n; i++) {
                carry += 10ull * w[i];
                w[i] = u32(carry);
                carry >>= 32;
            }
            if (carry) w[n++] = u32(carry);
        }
    }

    double approx() const {
        return n == 1 ? w[0] : ldexp(double((u64(w[n - 1]) << 32) + w[n - 2]), 32 * (n - 2));
    }

    u32 mod(u32 d) const {
        if (n == 1) return w[0] % d;
        u64 x = (u64(w[n - 1]) << 32) | w[n - 2];
        for (int i = n - 3; i >= 0; --i) x = ((x % d) << 32) | w[i];
        return x % d;
    }

    void multiply(u32 v) {
        u64 carry = 0;
        for (int i = 0; i < n; i++) {
            carry += u64(w[i]) * v;
            w[i] = u32(carry);
            carry >>= 32;
        }
        if (carry) w[n++] = u32(carry);
    }

    // For a rounded step, use floor(((t+1)*scale-1)/d). The caller has
    // checked that this gives a product in [t*scale, (t+1)*scale).
    Number reduce(int r, u32 d, u32 scale = 1) const {
        Number a = *this;
        if (scale != 1) {
            u64 t = scale - 1;
            for (int i = 0; i < n; i++) {
                t += u64(w[i]) * scale;
                a.w[i] = u32(t);
                t >>= 32;
            }
            if (t) a.w[a.n++] = u32(t);
        }
        if (r) {
            int64_t v = int64_t(a.w[0]) - r;
            a.w[0] = u32(v);
            v >>= 32;
            int i = 1;
            while (v && i < a.n) {
                v += a.w[i];
                a.w[i++] = u32(v);
                v >>= 32;
            }
            if (v) a.w[a.n++] = u32(v);
        }
        u64 t = 0;
        for (int i = a.n - 1; i >= 0; --i) {
            t = (t << 32) | a.w[i];
            a.w[i] = u32(t / d);
            t %= d;
        }
        while (a.n > 1 && !a.w[a.n - 1]) --a.n;
        return a;
    }
};

struct Op {
    int i, j;
    char c;
};

using Code = vector<Op>;
struct Item {
    u32 v;
    unsigned char a, b;
    char op; // 0 if already available, in which case a is the index
};

struct Factor {
    unsigned char mult, add;
    char sign;
};
// s is the program prefix of reusable values. back holds the unfinished
// suffix. Operand indices always refer to entries in s.
struct State {
    Number t;
    Item s[MAXS];
    Factor back[MAXOPS];
    int ns = 0, nb = 0;
    int append(Item it) {
        if (!it.op) return it.a;
        s[ns] = it;
        return ns++;
    }

    void push(Item d, Item a, char sign) {
        auto &step = back[nb++];
        step.mult = append(d);
        step.add = append(a);
        step.sign = sign;
        if (sign == '/')
            t = t.reduce(0, d.v, a.v);
        else
            t = t.reduce(sign == '-' ? -int(a.v) : int(a.v), d.v);
    }
};
// Deduplicate the existing constants and all one-instruction extensions.
struct Pool {
    static constexpr int H = 1 << 13;
    int size = 0;
    Item data[MAXV];
    int slot[H] = {}, mark[H] = {};
    int stamp = 0;
    static int hash(u32 v) { return (v * 0x9e3779b9u) >> (32 - 13); }
    inline int find(u32 v) const {
        int h = hash(v);
        while (mark[h] == stamp) {
            int p = slot[h];
            if (data[p].v == v) return p;
            h = (h + 1) & (H - 1);
        }
        return -1;
    }
    inline void add(u32 v, int i, int j, char op) {
        if (!v || v > CAP) return;
        int h = hash(v);
        while (mark[h] == stamp) {
            if (data[slot[h]].v == v) return;
            h = (h + 1) & (H - 1);
        }
        mark[h] = stamp;
        slot[h] = size;
        data[size++] = {v, (unsigned char)i, (unsigned char)j, op};
    }

    void build(const State &st) {
        size = 0;
        ++stamp;
        int n = st.ns;
        for (int i = 0; i < n; i++) add(st.s[i].v, i, 0, 0);
        assert(size == n);
        if (n >= MAXS - 1) return;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j <= i; j++) {
                int l = i, r = j;
                u32 x = data[i].v, y = data[j].v;
                if (x < y) {
                    swap(x, y);
                    swap(l, r);
                }
                add(x + y, l, r, '+');
                add(x - y, l, r, '-');
                if (u64(x) * y <= CAP) add(x * y, l, r, '*');
                add(x / y, l, r, '/');
            }
        }
    }
};

struct Candidate {
    double rank;
    u64 key;
    int parent;
    Item d, a;
    char sign;
    Item aux = {}, auxB = {};
    bool operator<(const Candidate &b) const { return rank < b.rank; }
};

struct Beam {
    vector<Candidate> v;
    vector<Candidate> out;
    double cutoff;
    int width;
    static constexpr size_t HASH = 1 << 15;
    u64 seen[HASH] = {};
    void reset(int w) {
        v.clear();
        width = w;
        cutoff = 1e200;
    }

    void trim() {
        if (v.empty()) return;
        sort(v.begin(), v.end());
        out.clear();
        memset(seen, 0, sizeof(seen));
        for (auto &c : v) {
            auto &entry = seen[(c.key * 0x9e3779b97f4a7c15ull) >> (64 - 15)];
            if (entry == c.key) continue;
            entry = c.key;
            out.push_back(c);
            if ((int)out.size() == width) break;
        }
        v.swap(out);
        if ((int)v.size() >= width) cutoff = v.back().rank;
    }

    void insert(Candidate c) {
        if (c.rank >= cutoff) return;
        v.push_back(c);
        if ((int)v.size() >= width * 4) trim();
    }
};

// Recombine short consecutive segments of the multiplication chain.
// The score includes the cost of rebuilding any constants the segment needs.
struct ChainSearch {
    struct Value {
        u64 v, deps;
        Op how;
    };
    struct Block {
        int d, a;
        char sign;
    };
    struct Term {
        int id;
        char op;
    };
    // A prefix of 56 values gives at most 56 + 4*56*57/2 entries.
    static constexpr int HC = 16384;
    static constexpr u64 LIMIT = 1000000000000000000ull;
    Value values[8192];
    int hash[HC] = {};
    int n = 0, prefixSize = 0;
    static int slot(u64 v) { return v * 0x9e3779b97f4a7c15ull >> 50; }
    int find(u64 v) const {
        int k = slot(v);
        while (hash[k]) {
            int i = hash[k] - 1;
            if (values[i].v == v) return i;
            k = (k + 1) & (HC - 1);
        }
        return -1;
    }
    void insert(u64 v, int i, int j, char op) {
        if (!v || v > LIMIT) return;
        int k = slot(v);
        u64 deps = values[i].deps | values[j].deps;
        while (hash[k]) {
            int h = hash[k] - 1;
            if (values[h].v == v) {
                if (h >= prefixSize &&
                    __builtin_popcountll(deps) < __builtin_popcountll(values[h].deps))
                    values[h] = {v, deps, {i, j, op}};
                return;
            }
            k = (k + 1) & (HC - 1);
        }
        hash[k] = n + 1;
        values[n++] = {v, deps, {i, j, op}};
    }

    void make() {
        for (int i = 0; i < prefixSize; i++) {
            u64 v = values[i].v;
            int k = slot(v);
            while (hash[k]) k = (k + 1) & (HC - 1);
            hash[k] = i + 1;
        }
        for (int i = 0; i < prefixSize; i++)
            for (int j = 0; j <= i; j++) {
                int l = i, r = j;
                if (values[l].v < values[r].v) swap(l, r);
                u64 x = values[l].v, y = values[r].v;
                insert(x + y, l, r, '+');
                insert(x - y, l, r, '-');
                if (__uint128_t(x) * y <= LIMIT) insert(x * y, l, r, '*');
                insert(x / y, l, r, '/');
            }
    }

    template <class Stop> void solve(Code &best, u32 a, u32 b, Stop limitReached) {
        int K = best.size();
        if (K < 8 || K > 130) return;
        // Extract the largest contiguous suffix of linear steps.
        int pos = K;
        int high = 1;
        int baseId = -1;
        vector<Block> chain;
        while (pos > 0) {
            int cur = pos - 1;
            Block f = {-1, -1, 0};
            if (best[cur].c != '*') {
                Op u = best[cur];
                if (u.i != cur + 1 || !cur) break;
                f.sign = u.c;
                f.a = u.j;
                cur--;
            }
            Op mul = best[cur];
            if (mul.c != '*') break;
            if (mul.i != cur + 1 && mul.j == cur + 1) swap(mul.i, mul.j);
            f.d = mul.j;
            high = max({high, f.d, f.a});
            if (high > cur + 1) break;
            chain.push_back(f);
            pos = cur;
            baseId = mul.i;
            if (baseId != pos + 1) break;
        }
        if (chain.empty() || pos > 54) return;
        reverse(chain.begin(), chain.end());
        int count = chain.size();
        n = prefixSize = pos + 2;
        values[0] = {a, 1, {}};
        values[1] = {b, 2, {}};
        for (int i = 0; i < pos; i++) {
            Op op = best[i];
            __uint128_t x = values[op.i].v;
            u64 y = values[op.j].v;
            if (!x || !y) return;
            if (op.c == '+') x += y;
            if (op.c == '-') x -= y;
            if (op.c == '*') x *= y;
            if (op.c == '/') x /= y;
            if (x > LIMIT || !x) return;
            values[i + 2] = {u64(x), values[op.i].deps | values[op.j].deps | (1ull << (i + 2)), op};
        }
        // Index the prefix and every value one instruction away. Each
        // entry stores all prefix instructions needed to produce it.
        make();
        auto val = [&](int i) { return i >= 0 ? values[i].v : 0; };
        auto deps = [&](int i) { return i >= 0 ? values[i].deps : 0; };
        auto off = [&](Block f) { return int64_t(val(f.a)) * (f.sign == '-' ? -1 : 1); };
        // Evaluate each rounded step once to capture its exact remainder.
        struct Affine {
            u64 d, s;
            int64_t r;
        };
        Affine tr[132];
        Number x;
        x.w[0] = u32(val(baseId));
        x.w[1] = u32(val(baseId) >> 32);
        x.n = 1 + (x.w[1] != 0);
        for (int k = 0; k < count; k++) {
            Block f = chain[k];
            if (val(f.d) > CAP || val(f.a) > CAP || x.n >= 12) return;
            x.multiply(val(f.d));
            if (f.sign == '/') {
                u32 c = val(f.a);
                tr[k] = {val(f.d), c, -int64_t(x.mod(c))};
                x = x.reduce(0, c);
            } else {
                tr[k] = {val(f.d), 1, off(f)};
                x = x.reduce(-int(off(f)), 1);
            }
        }
        Code found;
        int minK = K;
        auto apply = [&]() {
            if (!found.empty()) best.swap(found);
        };
        for (int sz = 2; sz <= 4; sz++)
            for (int start = 0; start + sz <= count; start++) {
                if (limitReached()) return apply();

                u64 must = 3 | deps(baseId);
                int fixed = 0;
                for (int k = 0; k < count; ++k)
                    if (k < start || k >= start + sz) {
                        must |= deps(chain[k].d) | deps(chain[k].a);
                        fixed += 1 + bool(chain[k].sign);
                    }
                if (fixed + __builtin_popcountll(must) >= minK + 2) continue;
                // Replacing a multiplier or a correction may free its entire
                // dependency chain. Emit instructions only after checking the cost.
                auto emit = [&](Term t1, Term t2, Term t3, Term t4) {
                    Term terms[] = {t1, t2, t3, t4};
                    u64 need = must;
                    int extra[4], hn = 0;
                    int ops = fixed;
                    for (auto t : terms)
                        if (t.id >= 0) {
                            ++ops;
                            need |= values[t.id].deps;
                            if (t.id >= prefixSize) {
                                bool has = false;
                                for (int i = 0; i < hn; i++)
                                    if (extra[i] == t.id) has = true;
                                if (!has) extra[hn++] = t.id;
                            }
                        }
                    if (ops + hn + __builtin_popcountll(need) - 2 >= minK) return;
                    Code sol;
                    auto output = [&](int i, char op, int j) {
                        sol.push_back({i, j, op});
                        return int(sol.size()) + 1;
                    };
                    int ref[60] = {0, 1};
                    for (int i = 2; i < prefixSize; i++)
                        if ((need >> i) & 1) {
                            auto op = values[i].how;
                            ref[i] = output(ref[op.i], op.c, ref[op.j]);
                        }
                    int newref[4];
                    for (int i = 0; i < hn; i++) {
                        auto op = values[extra[i]].how;
                        newref[i] = output(ref[op.i], op.c, ref[op.j]);
                    }
                    int cur = ref[baseId];
                    for (int k = 0; k < count; k++) {
                        if (k == start) {
                            for (auto t : terms)
                                if (t.id >= 0) {
                                    int id = t.id;
                                    if (id < prefixSize)
                                        id = ref[id];
                                    else
                                        for (int l = 0; l < hn; l++)
                                            if (extra[l] == id) {
                                                id = newref[l];
                                                break;
                                            }
                                    cur = output(cur, t.op, id);
                                }
                            k += sz - 1;
                        } else {
                            auto block = chain[k];
                            cur = output(cur, '*', ref[block.d]);
                            if (block.sign) cur = output(cur, block.sign, ref[block.a]);
                        }
                    }
                    if (cur != int(sol.size()) + 1) return;
                    minK = sol.size();
                    found.swap(sol);
                };

                Term skip = {-1, 0};
                auto t = tr[start], t2 = tr[start + 1];
                u64 D = t.d * t2.d, den = t.s * t2.s;
                int64_t R = t.r * int64_t(t2.d) + t2.r * int64_t(t.s);
                bool legal = true;
                for (int j = 2; j < sz; ++j) {
                    auto z = tr[start + j];
                    if (den != 1 || z.s != 1 || __uint128_t(D) * z.d > LIMIT ||
                        __uint128_t(abs(R)) * z.d > LIMIT) {
                        legal = false;
                        break;
                    }
                    D *= z.d;
                    R = R * int64_t(z.d) + z.r;
                }
                if (!legal) continue;
                auto signedTerm = [&](int64_t x) {
                    int i = x == 0 ? -1 : find(abs(x));
                    return Term{i, x < 0 ? '-' : '+'};
                };
                if (den > 1) {
                    // For this particular input, the window is (x*D+R)/den
                    // with an exact quotient. For each equivalent ratio num/div,
                    // find the interval of offsets giving the same rounded value.
                    auto ceilDiv = [](__int128_t x, u64 y) {
                        return int64_t((x + (x > 0 ? y - 1 : 0)) / __int128_t(y));
                    };
                    int64_t delta = ceilDiv(R, den);
                    auto tOff = signedTerm(delta);
                    u64 common = gcd(D, den);
                    u64 num0 = D / common, den0 = den / common;
                    for (int k = 0; k < n; k++) {
                        if (!(k & 127) && limitReached()) return apply();
                        u64 num = val(k);
                        if (num % num0) continue;
                        u64 step = num / num0;
                        if (den0 > LIMIT / step) continue;
                        u64 div = den0 * step;
                        int j = div == 1 ? -1 : find(div);
                        if (div != 1 && j < 0) continue;
                        Term prod = {k, '*'}, quot = {j, '/'};
                        if (!delta || tOff.id >= 0) emit(prod, quot, tOff, skip);
                        __int128_t partial = __int128_t(R) * step;
                        if (partial > __int128_t(LIMIT) * common ||
                            partial < -2 * __int128_t(LIMIT) * common)
                            continue;
                        int64_t low = ceilDiv(partial, common), high = low + int64_t(div) - 1;
                        if (low <= 0 && high >= 0) continue;
                        for (int i = 0; i < n; i++) {
                            int64_t value = val(i);
                            if (low <= value && value <= high) emit(prod, {i, '+'}, quot, skip);
                            if (low <= -value && -value <= high) emit(prod, {i, '-'}, quot, skip);
                        }
                    }
                    if (D % den) continue;
                    D /= den;
                    R /= int64_t(den);
                }
                // Replace x*D+R by (x*leading+offset)*mult+y. A missing
                // multiplier is 1 and a missing correction is 0.
                for (int last = -1; last < n; last++) {
                    if (!(last & 127) && limitReached()) return apply();
                    u64 mult = last < 0 ? 1 : val(last);
                    if (!mult || mult > D || (last >= 0 && mult == 1) || D % mult != 0) continue;
                    u64 first = D / mult;
                    int leading = first == 1 ? -1 : find(first);
                    if (first != 1 && leading < 0) continue;
                    if (fixed + __builtin_popcountll(must | deps(last) | deps(leading)) +
                            (last >= prefixSize) + (leading >= prefixSize) + (last >= 0) +
                            (leading >= 0) >=
                        minK + 2)
                        continue;

                    auto check = [&](int64_t y, int idx) {
                        int64_t x = R - y;
                        if (x % int64_t(mult)) return;
                        x /= int64_t(mult);
                        Term a = signedTerm(x);
                        if (x && a.id < 0) return;
                        emit({leading, '*'}, a, {last, '*'}, {idx, y < 0 ? '-' : '+'});
                    };
                    check(0, -1);
                    if (R == 0) continue;
                    for (int i = 0; i < n; i++) {
                        int64_t y = val(i);
                        check(y, i);
                        check(-y, i);
                    }
                }
            }
        apply();
    }
};

struct Solver {
    Clock::time_point deadline;
    double budget = 0;
    double elapsed() const {
        return budget + chrono::duration<double>(Clock::now() - deadline).count();
    }
    bool timeout() const { return Clock::now() >= deadline; }
    Code best;
    // Equal-length answers can have very different opportunities for local edits.
    vector<Code> candidates;
    u64 solutionSeen[512] = {};
    void remember(const Code &sol) {
        if (sol.size() < 7 || sol.size() > best.size() || sol.size() > 100) return;
        if (!candidates.empty() && candidates.back().size() > sol.size()) candidates.clear();
        if (candidates.size() >= 64) return;
        u64 h = 0;
        for (auto op : sol) h = (h + op.i + (op.j << 8) + (op.c << 16)) * 0x9e3779b97f4a7c15ull;
        auto &prev = solutionSeen[h >> 55];
        if (prev == h) return;
        prev = h;
        candidates.push_back(sol);
    }

    u32 seed = 123;
    u32 rng() {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed;
    }
    double random01() { return rng() * 0x1p-32; }
    Pool p;
    // A transition costs 1 to 6 operations, so only seven depths are live.
    Beam q[7];
    State root;
    // Construct generic fallback with decimal digits
    void fallback(const string &text) {
        auto add = [&](int i, char c, int j) {
            best.push_back({i, j, c});
            return (int)best.size() + 1;
        };
        int digits[11];
        digits[1] = add(0, '/', 0);
        digits[0] = add(0, '-', 0);
        for (int i = 2; i <= 10; i++) digits[i] = add(digits[i - 1], '+', digits[1]);
        int cur = digits[text[0] - '0'];
        for (size_t i = 1; i < text.size(); i++) {
            cur = add(cur, '*', digits[10]);
            if (text[i] != '0') cur = add(cur, '+', digits[text[i] - '0']);
        }
    }

    // Reorder the constant-building part of a candidate. Later constants
    // sometimes give an alternative way to build an earlier one.
    struct Closure {
        struct Edge {
            u64 inputs;
            int i, j, k;
            char op;
        };
        Edge edges[2 * (MAXS + 6) * (MAXS + 6)];
        int n = 0, m = 0, budget = 0;
        static constexpr u64 LIMIT = 1000000000000000000ull;
        u64 values[MAXS + 4];
        int id[MAXS + 4];
        u64 wanted = 0;
        int table[128] = {};
        int order[MAXS + 4];
        int calls = 0;
        int find(u64 v) const {
            if (v > LIMIT) return -1;
            int k = u32((v ^ (v >> 32)) * 0x9e3779b9u) >> 25;
            while (table[k]) {
                int p = table[k] - 1;
                if (values[p] == v) return p;
                k = (k + 1) & 127;
            }
            return -1;
        }
        int add(u64 v) {
            int at = find(v);
            if (at >= 0) return at;
            int k = u32((v ^ (v >> 32)) * 0x9e3779b9u) >> 25;
            while (table[k]) k = (k + 1) & 127;
            table[k] = n + 1;
            values[n] = v;
            return n++;
        }
        void link(u64 v, int i, int j, char op) {
            int k = find(v);
            if (k >= 2 && k != i && k != j) edges[m++] = {(1ull << i) | (1ull << j), i, j, k, op};
        }
        void graph() {
            for (int i = 0; i < n; i++)
                for (int j = 0; j <= i; j++) {
                    int l = i, r = j;
                    if (values[l] < values[r]) swap(l, r);
                    u64 x = values[l], y = values[r];
                    link(x + y, l, r, '+');
                    link(x - y, l, r, '-');
                    if (__uint128_t(x) * y <= LIMIT) link(x * y, l, r, '*');
                    link(x / y, l, r, '/');
                }
        }
        bool dfs(u64 avail, int used, int extra) {
            if (++calls > 200) return false;
            for (;;) {
                u64 before = avail;
                for (int i = 0; i < m; i++) {
                    auto &e = edges[i];
                    u64 bit = 1ull << e.k;
                    if (!(bit & wanted) || (bit & avail) || (e.inputs & ~avail)) continue;
                    avail |= bit;
                    order[used++] = i;
                }
                if (!(wanted & ~avail)) {
                    budget = used;
                    return true;
                }
                if (before == avail) break;
            }
            if (!extra) return false;
            u64 tried = avail;
            for (int i = 0; i < m; i++) {
                auto &e = edges[i];
                u64 bit = 1ull << e.k;
                if ((tried & bit) || (e.inputs & ~avail)) continue;
                tried |= bit;
                order[used] = i;
                if (dfs(avail | bit, used + 1, extra - 1)) return true;
            }
            return false;
        }
        bool feasible(int rem) {
            // Every way to compute a number needs the intersection of the
            // dependencies imposed by all recipes for that number.
            u64 must[MAXS + 4];
            fill(must, must + n, ~u64(0));
            must[0] = 1;
            must[1] = 2;
            for (;;) {
                bool change = false;
                for (int i = 0; i < m; i++) {
                    auto &e = edges[i];
                    u64 v = must[e.k] & (must[e.i] | must[e.j] | (1ull << e.k));
                    if (v != must[e.k]) {
                        must[e.k] = v;
                        change = true;
                    }
                }
                if (!change) break;
            }
            u64 actual = wanted;
            for (u64 bits = wanted; bits; bits &= bits - 1) actual |= must[__builtin_ctzll(bits)];
            int gap = rem + 2 - __builtin_popcountll(actual);
            if (gap < 0) return false;
            u64 save = wanted;
            wanted = actual;
            calls = 0;
            for (int k = 0; k <= gap && calls < 180; k++)
                if (dfs(3, 0, k)) return true;
            wanted = save;
            return false;
        }
        // A fresh intermediate can open several shorter recipes at once.
        // Try all its producers, then test whether the graph fits the budget.
        bool substitute(int rem, bool full = false, Clock::time_point end = Clock::time_point::max()) {
            static constexpr int H = 8192;
            int head[H] = {};
            struct Option {
                int i, j, next;
                u64 v;
                char op;
            };
            Option opts[2 * (MAXS + 6) * (MAXS + 6)];
            int cnt = 0;
            auto insert = [&](u64 v, int i, int j, char op) {
                if (!v || v > (full ? LIMIT : CAP) || find(v) >= 0) return;
                int slot = u32(v * 0x9e3779b9u) >> 19;
                opts[++cnt] = {i, j, head[slot], v, op};
                head[slot] = cnt;
            };
            for (int i = 0; i < n; i++)
                for (int j = 0; j <= i; j++) {
                    int l = i, r = j;
                    if (values[l] < values[r]) swap(l, r);
                    u64 x = values[l], y = values[r];
                    insert(x + y, l, r, '+');
                    insert(x - y, l, r, '-');
                    if (__uint128_t(x) * y <= (full ? LIMIT : CAP)) insert(x * y, l, r, '*');
                    insert(x / y, l, r, '/');
                }
            int old = m;
            int k = n++;
            wanted |= 1ull << k;
            for (int ii = cnt; ii; --ii) {
                if (full && !(ii & 63) && Clock::now() >= end) return false;
                u64 v = opts[ii].v;
                if (!v) continue;
                m = old;
                values[k] = v;
                int unique = -1;
                for (int h = ii; h; h = opts[h].next) {
                    auto &o = opts[h];
                    if (o.v != v) continue;
                    o.v = 0;
                    edges[m++] = {(1ull << o.i) | (1ull << o.j), o.i, o.j, k, o.op};
                    unique = unique == -1 ? m - 1 : -2;
                }
                int before = m;
                for (int i = 0; i <= k; i++) {
                    if (!full && unique >= 0 && (edges[unique].inputs >> i & 1)) continue;
                    int l = i, r = k;
                    if (values[l] < values[r]) swap(l, r);
                    u64 x = values[l], y = values[r];
                    if (full || unique < 0 || i == k) {
                        link(x + y, l, r, '+');
                        link(x - y, l, r, '-');
                        if (__uint128_t(x) * y <= LIMIT) link(x * y, l, r, '*');
                    }
                    link(x / y, l, r, '/');
                }
                if (m > before && feasible(rem)) return true;
            }
            return false;
        }
    };
    bool broadSearch = false;
    double totExtra = 0;
    u64 seenRepair[128] = {};
    void rewrite(const State &st, Item a, Item b, char op, bool tryExtra) {
        Closure g;
        // A near miss can tie after rebuilding its constants and then
        // yield an even shorter program when we regroup the final steps.
        int rem = int(best.size()) - (tryExtra || !broadSearch ? 1 : 0);
        int ref[MAXS];
        for (int i = 0; i < st.ns; i++) ref[i] = g.add(st.s[i].v);
        g.add(a.v);
        if (op) g.add(b.v);
        int x = g.add(st.t.w[0]);
        int left = st.nb;
        // Fold the initial part of the multiplication chain into the graph
        // while all values still fit. The remaining suffix stays fixed.
        while (left && g.n <= MAXS) {
            const auto &factor = st.back[left - 1];
            __uint128_t v = __uint128_t(g.values[x]) * st.s[factor.mult].v;
            if (v > Closure::LIMIT) break;
            auto mid = v;
            if (factor.sign) {
                u32 y = st.s[factor.add].v;
                if (factor.sign == '+') v += y;
                if (factor.sign == '-') v -= y;
                if (factor.sign == '/') v /= y;
            }
            if (v > Closure::LIMIT) break;
            g.add(mid);
            x = g.add(v);
            --left;
        }
        g.wanted = 3 | (1ull << x);
        for (int i = 0; i < left; i++) {
            auto &f = st.back[i];
            g.wanted |= 1ull << ref[f.mult];
            rem--;
            if (f.sign) {
                g.wanted |= 1ull << ref[f.add];
                rem--;
            }
        }
        int required = __builtin_popcountll(g.wanted) - 2;
        if (rem < required) return;
        g.graph();
        if (!g.feasible(rem)) {
            if (broadSearch || !tryExtra || required == rem || totExtra > .025 ||
                deadline - Clock::now() < chrono::milliseconds(8))
                return;
            u64 hash = g.wanted;
            for (int i = 2; i < g.n; i++) hash = (hash ^ g.values[i]) * 0x9e3779b97f4a7c15ull;
            auto &old = seenRepair[hash >> 57];
            if (hash == old) return;
            old = hash;
            double start = elapsed();
            bool ok = g.substitute(rem);
            totExtra += elapsed() - start;
            if (!ok) return;
        }
        Code sol;
        auto add = [&](int i, char c, int j) {
            sol.push_back({i, j, c});
            return (int)sol.size() + 1;
        };
        g.id[0] = 0;
        g.id[1] = 1;
        for (int j = 0; j < g.budget; j++) {
            auto &e = g.edges[g.order[j]];
            g.id[e.k] = add(g.id[e.i], e.op, g.id[e.j]);
        }
        int cur = g.id[x];
        for (int i = left - 1; i >= 0; i--) {
            auto &f = st.back[i];
            cur = add(cur, '*', g.id[ref[f.mult]]);
            if (f.sign) cur = add(cur, f.sign, g.id[ref[f.add]]);
        }
        if (cur == int(sol.size()) + 1 && sol.size() <= best.size()) {
            if (sol.size() < best.size()) best = sol;
            if (broadSearch) remember(sol);
        }
    }

    void answer(const State &st, Item a, Item b = {}, char op = 0, bool optimize = true) {
        Code sol;
        auto add = [&](int i, char c, int j) {
            sol.push_back({i, j, c});
            return int(sol.size()) + 1;
        };
        auto emit = [&](Item i) { return i.op ? add(i.a, i.op, i.b) : int(i.a); };
        for (int i = 2; i < st.ns; i++) emit(st.s[i]);
        auto reuse = [&](Item it) {
            if (!it.op) return int(it.a);
            for (int i = 0; i < st.ns; i++)
                if (st.s[i].v == it.v) return i;
            return emit(it);
        };
        int cur = reuse(a);
        if (op) {
            int k = a.v == b.v ? cur : reuse(b);
            cur = add(cur, op, k);
        }
        for (int i = st.nb - 1; i >= 0; --i) {
            auto f = st.back[i];
            cur = add(cur, '*', f.mult);
            if (f.sign) cur = add(cur, f.sign, f.add);
        }
        // Discard unused preparations.
        vector<int> used(sol.size() + 2);
        used[cur] = 1;
        for (int i = int(sol.size()) - 1; i >= 0; i--)
            if (used[i + 2]) {
                used[sol[i].i] = 1;
                used[sol[i].j] = 1;
            }
        used[0] = 0;
        used[1] = 1;
        int cnt = 0;
        for (int i = 0; i < (int)sol.size(); i++)
            if (used[i + 2]) {
                sol[cnt] = {used[sol[i].i], used[sol[i].j], sol[i].c};
                used[i + 2] = cnt + 2;
                cnt++;
            }
        sol.resize(cnt);
        if (sol.size() < best.size()) {
            best = sol;
        }
        if (optimize) remember(sol);
        if (optimize && sol.size() <= best.size() + 1 + broadSearch)
            rewrite(st, a, b, op, sol.size() <= best.size());
    }

    // Finish directly from one or two values in the one-step closure.
    int direct(const State &st, int depth) {
        if (st.t.n > 1) return 100;
        u32 x = st.t.w[0];
        int pos = p.find(x);
        if (pos >= 0) {
            answer(st, p.data[pos]);
            return int(p.data[pos].op != 0);
        }
        int limit = min(4, int(best.size()) + 2 - depth);
        if (limit < 3) return 100;
        for (int i = 0; i < p.size; i++) {
            if (i >= st.ns && limit <= 3) break;
            u32 a = p.data[i].v;
            auto check = [&](u32 val, char op, bool rev = false) {
                int j = p.find(val);
                if (j < 0) return;
                int cost = 1 + (i >= st.ns) + (j >= st.ns);
                if (cost < limit) {
                    limit = cost;
                    answer(st, p.data[rev ? j : i], p.data[rev ? i : j], op);
                }
            };
            if (a < x) check(x - a, '+');
            if (a > x) check(a - x, '-');
            if (a <= CAP && x <= CAP - a) check(a + x, '-', true);
            if (x % a == 0) check(x / a, '*');
            if (a > x) {
                u32 den = a / x;
                if (a - den * x < den) check(den, '/');
            }
            if (limit == 2) break;
        }
        return limit == 4 ? 100 : limit;
    }

    int curDepth = 0, curIdx = 0;
    int curSize = 0;
    const State *current = nullptr;
    u64 low;
    double curT = 0, jitter = 0;
    double weights[MAXOPS + 8][MAXS + 1];
    u64 curHash = 0;
    void push(int cost, Item d, Item a, char sign, u32 adjustment = 0, Item aux = {}, Item auxB = {}) {
        if (aux.op && aux.v == d.v) return;
        int h = curDepth + cost;
        if (h > (int)best.size() + 1 + broadSearch || h >= MAXOPS) return;
        auto &b = q[h % 7];
        double score = sign == '/' ? (curT * a.v + adjustment) / d.v
                                   : (curT - (sign == '-' ? -double(a.v) : double(a.v))) / d.v;
        if (score <= CAP && score >= 1) {
            u32 x = u32(score + 0.5);
            int pos = p.find(x);
            if (pos >= 0 && h + int(pos >= curSize) <= (int)best.size() + 1 + broadSearch) {
                State s = *current;
                if (aux.op) s.append(aux);
                if (auxB.op) s.append(auxB);
                s.push(d, a, sign);
                if (s.t.n == 1 && s.t.w[0] == p.data[pos].v) answer(s, p.data[pos]);
                return;
            }
            if (haveTwo && h + 1 <= int(best.size()) + broadSearch) {
                int idx = two.lookup(x);
                if (idx >= p.size) {
                    State s = *current;
                    if (aux.op) s.append(aux);
                    if (auxB.op) s.append(auxB);
                    s.push(d, a, sign);
                    if (s.ns < MAXS && s.t.n == 1 && s.t.w[0] == x) {
                        auto [value, via] = two.list[idx];
                        int i = s.append(via);
                        if (value.a == curSize) value.a = i;
                        if (value.b == curSize) value.b = i;
                        answer(s, value);
                        return;
                    }
                }
            }
        }
        double metric =
            score * weights[h][curSize + bool(d.op) + bool(a.op) + bool(aux.op) + bool(auxB.op)];
        if (score <= 0 || metric >= b.cutoff) return;
        if (jitter > 0) metric *= 1 + jitter * random01();
        if (metric >= b.cutoff) return;
        // Group equal residuals without constructing a Number for each
        // candidate. Remove powers of two and invert the odd part mod 2^32.
        // A collision only affects pruning. Accepted steps use exact arithmetic.
        u64 key;
        memcpy(&key, &score, 8);
        int shift = __builtin_ctz(d.v);
        u32 odd = d.v >> shift, x = (3 * odd) ^ 2;
        x *= 2 - odd * x;
        x *= 2 - odd * x;
        x *= 2 - odd * x;
        u64 numerator =
            sign == '/' ? low * a.v + adjustment : low - (sign == '-' ? -int(a.v) : int(a.v));
        u32 fingerprint = u32(numerator >> shift) * x;
        key = (key >> 4) ^ u64(fingerprint) * 0x7f4a7c15u;
        if (diversifyPools && curDepth < 13)
            key ^= curHash + u64(d.v) * 0x9e3779b97f4a7c15ull + u64(a.v) * 0x45d9f3bu + sign;
        b.insert({metric, key, curIdx, d, a, sign, aux, auxB});
    }

    // Find an offset that takes two new arithmetic instructions to produce.
    void deepOffset(Item d, u32 r, char sign) {
        int depth = 4 + bool(d.op);
        if (!r || (sign == '+' && r >= curT)) return;
        if (haveTwo) {
            for (int k = 0; k < 3 && r <= CAP; k++, r += d.v) {
                if (sign == '+' && r >= curT) break;
                int idx = two.lookup(r);
                if (idx < p.size) continue;
                auto &e = two.list[idx];
                push(depth, d, e.it, sign, 0, e.via);
            }
            return;
        }
        if (p.find(r) >= 0) return;
        const unsigned char k = curSize;
        for (unsigned char i = 0; i < k; i++) {
            u32 a = p.data[i].v;
            int ix;
            if (r > a) {
                ix = p.find(r - a);
                if (ix >= k) push(depth, d, {r, k, i, '+'}, sign, 0, p.data[ix]);
            } else {
                ix = p.find(a - r);
                if (ix >= k) push(depth, d, {r, i, k, '-'}, sign, 0, p.data[ix]);
            }
            ix = p.find(a + r);
            if (ix >= k) push(depth, d, {r, k, i, '-'}, sign, 0, p.data[ix]);
            if (a > 1 && r % a == 0) {
                ix = p.find(r / a);
                if (ix >= k) push(depth, d, {r, k, i, '*'}, sign, 0, p.data[ix]);
            }
        }
    }

    void threeOffset(Item d, u32 r, char sign) {
        if (!r || (sign == '+' && r >= curT) || two.lookup(r) >= 0 || p.find(r) >= 0) return;
        const unsigned char n = curSize, next = n + 1;
        auto check = [&](u32 v, unsigned char a, unsigned char b, char op) {
            int j = two.lookup(v);
            if (j < p.size) return;
            auto [it, via] = two.list[j];
            push(5 + bool(d.op), d, {r, a, b, op}, sign, 0, via, it);
        };
        for (unsigned char i = 0; i < n; i++) {
            u32 a = p.data[i].v;
            if (r > a)
                check(r - a, next, i, '+');
            else
                check(a - r, i, next, '-');
            check(a + r, next, i, '-');
            if (a > 1 && r % a == 0) check(r / a, next, i, '*');
        }
    }

    // A partial table of two-instruction expressions. Keep one entry per
    // hash bucket and check its value on lookup. The first operand is "via".
    struct TwoPool {
        static constexpr int H = 1 << 16;
        struct Entry {
            Item it, via;
        };
        Entry list[H + MAXV];
        u64 slot[H] = {};
        u32 base = 0;
        int count = 0;
        static u32 hash(u32 v) { return (v * 0x9e3779b9u) >> 16; }
        inline int lookup(u32 v) const {
            int k = hash(v);
            u64 e = slot[k];
            return u32(e) == v && u32(e >> 32) >= base ? int(u32(e >> 32) - base) : -1;
        }
        inline void add(Item it, Item aux) {
            if (!it.v || it.v > CAP) return;
            u32 v = it.v;
            int k = hash(v);
            if (u32(slot[k] >> 32) >= base) return;
            slot[k] = (u64(base + count) << 32) | v;
            list[count++] = {it, aux};
        }
        void make(const Pool &p, unsigned char n) {
            if (base >= 0xff000000u) {
                memset(slot, 0, sizeof(slot));
                base = 0;
            }
            base += count + 1;
            count = 0;
            for (int i = 0; i < p.size; i++) {
                slot[hash(p.data[i].v)] = (u64(base + i) << 32) | p.data[i].v;
                list[count++] = {p.data[i], {}};
            }
            for (int i = n; i < p.size; i++) {
                Item a = p.data[i];
                u32 x = a.v;
                for (unsigned char j = 0; j < n; j++) {
                    u32 y = p.data[j].v;
                    if (a.op == '*' || a.op == '/' || j >= max(a.a, a.b)) {
                        add({x + y, n, j, '+'}, a);
                        if (x > y)
                            add({x - y, n, j, '-'}, a);
                        else
                            add({y - x, j, n, '-'}, a);
                    }
                    if (a.op != '*' && u64(x) * y <= CAP) add({x * y, n, j, '*'}, a);
                    {
                        u32 least = n <= 12 ? 40 : n * n * n / 2;
                        if (x / y > least)
                            add({x / y, n, j, '/'}, a);
                        else if (y / x > least)
                            add({y / x, j, n, '/'}, a);
                    }
                }
                if (u64(x) * x <= CAP) add({x * x, n, n, '*'}, a);
            }
        }
    } two;
    bool haveTwo;
    int activeWidth;
    void bigFactors(const State &st, double *cut) {
        unsigned char n = curSize;
        int width = activeWidth;
        haveTwo = (n <= 15 || (n <= 34 && curIdx * 3 < width)) && curDepth + 3 <= int(best.size());
        if (!haveTwo) return;
        two.make(p, n);
        u32 least = u32(min(1e9, max(cut[3], double(n * n * n))));
        u32 least4 = u32(min(1e9, max(cut[4], double(n * n * n * 4))));
        for (int i = p.size; i < two.count; i++) {
            Item d = two.list[i].it, aux = two.list[i].via;
            u32 v = d.v;
            if (v < least) continue;
            u32 r = st.t.mod(v);
            if (!r) push(3, d, {}, 0, 0, aux);
            if (v < least4) continue;
            auto check = [&](u32 y, char sign) {
                int k = two.lookup(y);
                if (k < 0 || i == k || (sign == '+' && y >= curT)) return;
                auto [a, b] = two.list[k];
                if (!b.op) {
                    if (y == aux.v)
                        push(4, d, {y, n, 0, 0}, sign, 0, aux);
                    else
                        push(4 + bool(a.op), d, a, sign, 0, aux);
                } else if (b.v == aux.v) {
                    push(5, d, a, sign, 0, aux);
                } else if (v >= cut[6]) {
                    if (a.a == n) a.a = n + 1;
                    if (a.b == n) a.b = n + 1;
                    push(6, d, a, sign, 0, aux, b);
                }
            };
            check(r, '+');
            check(v - r, '-');
            if (v >= 100000 && (n < 10 || (broadSearch && n <= 16))) {
                check(v + r, '+');
                check(v + v - r, '-');
                if (v * 2 < CAP) {
                    check(2 * v + r, '+');
                    check(3 * v - r, '-');
                }
            }
        }
    }

    void rounded(Item mult, u32 r, double cut) {
        u32 v = mult.v;
        if (!r) return;
        int n = curSize;
        int extra = bool(mult.op);
        double minimum = extra ? max(200., double(n * n * n)) : max(24., double(n * n));
        u32 limit = u32(v / max(cut, minimum));
        if (limit < 2) return;
        // The reduced fraction u/a has to lie in [r/v,(r+1)/v).
        // Jump over runs of left or right turns in the Stern-Brocot tree.
        u32 b = 1, d = 1, L = r, R = v - r - 1;
        while (b + d <= limit) {
            if (L > R + d) {
                u32 k = (L - 1) / (R + d);
                b += k * d;
                L -= k * (R + d);
            } else if (R >= L + b) {
                u32 k = R / (L + b);
                d += k * b;
                R -= k * (L + b);
            } else {
                u32 e = b + d;
                u32 delta = u64(v - r) * e % v;
                for (u32 i = 1; i <= 16 && i * e <= limit; i++) {
                    u32 a = i * e;
                    int j = p.find(a);
                    if (j >= n)
                        push(3 + extra, mult, p.data[j], '/', i * delta);
                    else if (haveTwo && j < 0 && a <= u32(limit / max(3, n / 2))) {
                        int k = two.lookup(a);
                        if (k >= p.size) {
                            auto [it, via] = two.list[k];
                            push(4 + extra, mult, it, '/', i * delta, via);
                        }
                    }
                }
                return;
            }
        }
    }

    // Keep a wider fringe of candidates using just exact factors and
    // cheap corrections. Only the best states need full enumeration.
    void partial(const State &st, double *cut) {
        int n = st.ns;

        for (int i = 0; i < p.size; i++) {
            Item d = p.data[i];
            u32 v = d.v;
            bool nd = i >= n;
            if (v < 2 || v < cut[1 + nd]) continue;
            u32 r = st.t.mod(v);
            if (!r) push(1 + nd, d, {}, 0);
            if (v < cut[2 + nd]) continue;
            u32 neg = v - r;
            if (!nd) {
                for (int j = 0; j < n; j++) {
                    u32 y = p.data[j].v;
                    u32 rem = y % v;
                    if (rem == r && y < curT) push(2, d, p.data[j], '+');
                    if (rem == neg) push(2, d, p.data[j], '-');
                }
            }
            // Shift the quotient to reuse a cheaper remainder. The short
            // cases have enough width to try these moves on the fringe.
            if (broadSearch && !nd && r) {
                if (v >= cut[3])
                    for (u32 k = 1; k <= 4 && k * v < CAP; k++) {
                        int l = p.find(k * v + r), z = p.find(k * v + neg);
                        if (l >= n && k * v + r < curT) push(3, d, p.data[l], '+');
                        if (z >= n) push(3, d, p.data[z], '-');
                    }
                if (v >= max(150000., cut[4]) && n + 2 <= MAXS) {
                    deepOffset(d, r, '+');
                    deepOffset(d, neg, '-');
                }
            }
            int a = p.find(r), b = p.find(neg);
            if (a >= 0 && a != i && r < curT) push(2 + nd + (a >= n), d, p.data[a], '+');
            if (b >= 0 && b != i) push(2 + nd + (b >= n), d, p.data[b], '-');
        }
    }

    void expand(const State &st) {
        p.build(st);
        int n = st.ns;
        curT = st.t.approx();
        if (direct(st, curDepth) <= 2 || int(best.size()) <= curDepth + 1) return;
        curHash = st.t.w[0];
        if (diversifyPools && curDepth < 13) {
            for (int i = 2; i < st.ns; i++) {
                u64 h = st.s[i].v * 0x9e3779b97f4a7c15ull;
                curHash ^= h ^ (h >> 33) * 0x65432f3ba1c9de57ull;
            }
        }
        current = &st;
        low = (u64(st.t.w[1]) << 32) | st.t.w[0];
        curSize = n;
        if (st.ns < 6) {
            auto &b = q[(curDepth + 1) % 7];
            for (int i = n; i < p.size; i++) {
                Item a = p.data[i];
                double qv = curT * (1.0 + random01()) * weights[curDepth + 1][n + 1];
                if (qv < b.cutoff)
                    b.insert({qv, curHash + u64(a.v) * 0xf00d123ull + st.s[n - 1].v, curIdx, {}, a, 0});
            }
        }
        double threshold[7];
        for (int k = 1; k <= 6; k++)
            threshold[k] = max(0., (curT - CAP) * weights[curDepth + k][min(MAXS, n + min(k - 1, 4))] /
                                       q[(curDepth + k) % 7].cutoff);
        if (curIdx >= activeWidth) {
            haveTwo = false;
            partial(st, threshold);
            return;
        }
        bigFactors(st, threshold);
        for (int i = 0; i < p.size; i++) {
            Item d = p.data[i];
            u32 v = d.v;
            bool nd = i >= n;
            if (v < 2 || v < threshold[1 + nd]) continue;
            u32 r = st.t.mod(v);
            if (!r) push(1 + nd, d, {}, 0);
            if (v < threshold[2 + nd]) continue;
            u32 neg = v - r;
            if (!nd && v >= max(2000., threshold[4]) && n + 2 <= MAXS) {
                deepOffset(d, r, '+');
                deepOffset(d, neg, '-');
            }
            if (nd && v >= max(50000., threshold[5]) && haveTwo) {
                deepOffset(d, r, '+');
                deepOffset(d, neg, '-');
            }
            if (haveTwo && v >= max(100000., threshold[5 + nd])) {
                threeOffset(d, r, '+');
                threeOffset(d, neg, '-');
            }
            double lim = v / max(3., threshold[2 + nd]);
            for (int j = 0; j < n; j++) {
                u32 a = p.data[j].v;
                u32 rem = a % v;
                if (rem == r && a < curT) push(2 + nd, d, p.data[j], '+');
                if (rem == neg) push(2 + nd, d, p.data[j], '-');
                if (a > 1 && a <= lim) {
                    u32 delta = u64(neg) * a % v;
                    if (delta < a) push(2 + nd, d, p.data[j], '/', delta);
                }
            }
            if (v < threshold[3 + nd] || (nd && v < 1500) || (v < 16 && n >= 7)) continue;
            rounded(d, r, threshold[3 + nd]);
            if (!nd && (v < 10000 || n < 7)) {
                for (int j = n; j < p.size; j++) {
                    u32 a = p.data[j].v;
                    u32 rem = a % v;
                    if (rem == r && a < curT) push(3, d, p.data[j], '+');
                    if (rem == neg) push(3, d, p.data[j], '-');
                    if (a > 1 && a <= lim) {
                        u32 delta = u64(neg) * a % v;
                        if (delta < a) push(3, d, p.data[j], '/', delta);
                    }
                }
            } else {
                // For a large multiplier, look up likely congruent corrections directly.
                for (u32 j = 0; j <= min(u32(4), CAP / v); j++) {
                    int k = p.find(j * v + r);
                    if (k >= n && p.data[k].v < curT && k != i) push(3 + nd, d, p.data[k], '+');
                    k = p.find(j * v + neg);
                    if (k >= n && k != i) push(3 + nd, d, p.data[k], '-');
                }
            }
        }
    }

    struct Start {
        Item pool[12];
        int n;
        Item d, a;
        char sign;
        double ratio;
        u64 key;
    };
    vector<Start> startAt[13];
    struct Reminder {
        u32 v, r;
    };
    Reminder rems[1 << 16] = {};
    u32 initMod(u32 d) {
        auto &rr = rems[(d * 0x9e3779b9u) >> 16];
        if (rr.v != d) {
            rr.v = d;
            rr.r = root.t.mod(d);
        }
        return rr.r;
    }
    State prep;
    int prefixes = 0;
    void record(int i, int j, char sign) {
        int n = prep.ns;
        u32 d = prep.s[i].v, a = sign ? prep.s[j].v : 0;
        int depth = n - 1 + (sign != 0);
        double ratio = d / double(sign == '/' ? a : 1);
        if (ratio < 1 << (2 * n - (broadSearch ? 4 : 2))) return;
        u64 id = u64(d) * 0x9e3779b97f4a7c15ull + u64(a) * 0x45d9f3bu + sign;
        Start s{};
        s.n = n;
        s.d = {d, (unsigned char)i, 0, 0};
        s.a = {a, (unsigned char)j, 0, 0};
        s.sign = sign;
        s.key = id;
        s.ratio = ratio;
        copy(prep.s + 2, prep.s + n, s.pool + 2);
        startAt[depth].push_back(s);
    }

    void startMatch(int i, int j, u32 r) {
        u32 d = prep.s[i].v, a = prep.s[j].v;
        u32 x = a % d;
        if (x == r && a < curT) record(i, j, '+');
        if (x == d - r) record(i, j, '-');
        if (a > 1 && d / a >= 32 && u64(d - r) * a % d < a) record(i, j, '/');
    }

    // A power or a nearby integer can be far cheaper via an addition chain
    // than a sequence of small factors. Check the candidate with exact limbs.
    struct Power {
        u32 base;
        int exponent, offset;
        u32 divisor;
    };
    vector<Power> powers;
    vector<int> chains[345];
    void findPowers() {
        for (u32 div = 1; div <= 16; ++div) {
            Number goal = root.t;
            goal.multiply(div);
            double t = goal.approx();
            double bits = log2(t);
            for (int e = 2; e <= min(340, int(bits) + 1); e++) {
                double x = exp2(bits / e);
                if (x > CAP + 0.5) continue;
                u32 b = u32(x + 0.5);
                if (b < 2 || abs(x - b) > min(0.5, 2.e9 * x / t + 1.e-5)) continue;
                Number val;
                val.w[0] = 1;
                for (int i = 0; i < e; i++) val.multiply(b);
                int64_t delta = int32_t(goal.w[0] - val.w[0]);
                if (abs(delta) > CAP) continue;
                Number exact = goal.reduce(int(delta), 1);
                if (exact.n != val.n || !equal(val.w, val.w + val.n, exact.w)) continue;
                if (delta <= 0 && delta > -int(div)) delta = 0;
                if ((t < 1e12 && abs(delta) > 1) || (t < 1e19 && abs(delta) > 10000)) continue;
                powers.push_back({b, e, int(delta), div});
            }
        }
    }

    bool makeChain(vector<int> &a, int target, int left) {
        int x = a.back();
        if (!left) return x == target;
        if ((x << left) < target) return false;
        for (int i = int(a.size()) - 1; i >= 0; i--) {
            int y = x + a[i];
            if (y > target) continue;
            if ((y << (left - 1)) < target) break;
            a.push_back(y);
            if (makeChain(a, target, left - 1)) return true;
            a.pop_back();
        }
        return false;
    }

    void powerAnswer(const Power &z, int base, int offset, int divisor) {
        auto &chain = chains[z.exponent];
        if (chain.empty()) {
            chain.push_back(1);
            for (int k = 1; !makeChain(chain, z.exponent, k); k++) {
            }
        }
        if (prep.ns - 2 + chain.size() - 1 + bool(z.offset) + (z.divisor > 1) >= best.size()) return;
        Code sol;
        auto add = [&](int i, char c, int j) {
            sol.push_back({i, j, c});
            return int(sol.size()) + 1;
        };
        for (int i = 2; i < prep.ns; i++) add(prep.s[i].a, prep.s[i].op, prep.s[i].b);
        int at[345];
        int cur = at[1] = base;
        for (size_t i = 1; i < chain.size(); i++)
            cur = at[chain[i]] = add(cur, '*', at[chain[i] - chain[i - 1]]);
        if (z.offset) cur = add(cur, z.offset > 0 ? '+' : '-', offset);
        if (z.divisor > 1) add(cur, '/', divisor);
        best = sol;
    }
    u64 smallT = 0;
    // For small targets, match complementary expressions from the same
    // prefix. For example, test both X*Y+Z and floor(X*Y/Z).
    void smallCheck() {
        u64 t = smallT;
        int n = prep.ns;
        auto save = [&](int i, int j, char op, int k = -1, char last = 0, bool twice = false) {
            State s = prep;
            auto materialize = [&](int z) {
                auto [it, via] = two.list[z];
                auto put = [&](Item a) {
                    for (int l = n; l < s.ns; ++l)
                        if (s.s[l].v == a.v) return l;
                    return s.append(a);
                };
                if (via.op) {
                    int l = put(via);
                    if (it.a == n) it.a = l;
                    if (it.b == n) it.b = l;
                }
                return put(it);
            };
            unsigned char a = materialize(i), b = materialize(j);
            if (k < 0)
                answer(s, {s.s[a].v, a, 0, 0}, {s.s[b].v, b, 0, 0}, op, false);
            else {
                unsigned char c = materialize(k);
                if (twice) {
                    // Keep just the dependencies of the shared subexpression.
                    unsigned char mid = s.append({u32(u64(s.s[a].v) * s.s[b].v), a, b, op});
                    Item half = {u32(t / 2), mid, c, last};
                    answer(s, half, half, '+', false);
                } else
                    answer(s, {0, a, b, op}, {s.s[c].v, c, 0, 0}, last, false);
            }
        };
        for (int i = 0; i < two.count; i++) {
            u32 x = two.list[i].it.v;
            if (t <= 2 * CAP) {
                auto check = [&](u64 y, char op) {
                    if (y > CAP) return;
                    int j = two.lookup(u32(y));
                    if (j >= 0 && (op != '+' || i >= j)) save(i, j, op);
                };
                if (x < t) check(t - x, '+');
                if (x > t) {
                    check(x - t, '-');
                    u32 den = x / t;
                    if (x - den * t < den) check(den, '/');
                }
            }
            // Build the numerator and denominator from the same small
            // graph. Neither side has to be available in one instruction.
            if (n <= 5 && i >= p.size && t <= CAP && best.size() >= 7) {
                for (int j = 0; j < n; j++) {
                    u64 z = u64(x) * p.data[j].v;
                    if (z <= t) continue;
                    u64 den = z / t;
                    if (den <= CAP && z - den * t < den) {
                        int k = two.lookup(u32(den));
                        if (k >= 0) save(i, j, '*', k, '/');
                    }
                }
            }
            u64 q = t / x;
            if (q > CAP) continue;
            u32 r = t - q * x;
            if (!r) {
                int j = two.lookup(u32(q));
                if (j >= 0 && i >= j) save(i, j, '*');
            }
            if (x >= 32 && best.size() >= 8) {
                auto pair = [&](u32 m, u32 c, char op) {
                    int j = two.lookup(m);
                    if (j < 0) return;
                    int k = two.lookup(c);
                    if (k >= 0) save(i, j, '*', k, op);
                };
                if (q) pair(q, r, '+');
                pair(q + 1, x - r, '-');
            }
        }
        for (int i = 0; i < p.size; i++) {
            u32 x = p.data[i].v;
            for (int j = 0; j <= i; ++j) {
                u32 y = p.data[j].v;
                u64 z = u64(x) * y;
                u64 w = z > t ? z - t : t - z;
                if (w <= CAP) {
                    int k = two.lookup(u32(w));
                    if (k >= 0) save(i, j, '*', k, z > t ? '-' : '+');
                }
                // Doubling an intermediate result needs only one addition.
                if (t % 2 == 0 && t <= 2ull * CAP && best.size() >= 8 && z <= t / 2 + CAP) {
                    u64 gap = z > t / 2 ? z - t / 2 : t / 2 - z;
                    int k = two.lookup(u32(gap));
                    if (k >= 0) save(i, j, '*', k, z > t / 2 ? '-' : '+', true);
                }
                if (z > t) {
                    u64 den = z / t;
                    if (den <= CAP && z - den * t < den) {
                        int k = two.lookup(u32(den));
                        if (k >= 0) save(i, j, '*', k, '/');
                    }
                }
            }
        }
        if (t < 1000000000)
            for (int k = 0; k < p.size; k++) {
                u64 c = p.data[k].v;
                for (int j = 0; j < p.size && (k < n || j < n || n <= 5 || best.size() >= 11); j++) {
                    u32 y = p.data[j].v;
                    auto check = [&](u64 x, char op) {
                        if (x > CAP) return;
                        int i = two.lookup(u32(x));
                        if (i >= p.size) save(i, j, '*', k, op);
                    };
                    if (t > c && (t - c) % y == 0) check((t - c) / y, '+');
                    if ((t + c) % y == 0) check((t + c) / y, '-');
                    // floor(x*y/c) == t can have several exact integer
                    // preimages. Try short intervals even when c > y.
                    if (c <= y || (n <= 5 && (j < n || k < n) && c <= 8ull * y)) {
                        u64 lo = (t * c + y - 1) / y;
                        u64 hi = min<u64>(CAP, ((t + 1) * c - 1) / y);
                        for (u64 x = lo; x <= hi; ++x) check(x, '/');
                    }
                }
            }
    }

    struct PairRef {
        uint16_t l, r;
        char op;
    };
    PairRef refs[TwoPool::H + MAXV];
    void addThird(int n, int w) {
        auto add = [&](u32 v, int i, int j, char op) {
            int pos = two.count;
            two.add({v, 0, 0, 0}, {});
            if (pos != two.count) refs[pos] = {uint16_t(i), uint16_t(j), op};
        };
        auto combine = [&](int i, int j) {
            u32 x = two.list[i].it.v, y = two.list[j].it.v;
            if (x < y) {
                swap(x, y);
                swap(i, j);
            }
            add(x + y, i, j, '+');
            add(x - y, i, j, '-');
            if (u64(x) * y <= CAP) add(x * y, i, j, '*');
            if (x / y > 30) add(x / y, i, j, '/');
        };
        for (int i = n; i < p.size; ++i)
            for (int j = n; j < i; ++j) combine(i, j);
        for (int i = p.size; i < w; ++i) {
            for (int j = 0; j < n; ++j) combine(i, j);
            int via = p.find(two.list[i].via.v);
            if (via >= n) combine(i, via);
            u32 x = two.list[i].it.v;
            if (u64(x) * x <= CAP) add(x * x, i, i, '*');
        }
    }

    void prepWide(int mask) {
        p.build(prep);
        int n = prep.ns;
        two.make(p, n);
        if (smallT) smallCheck();
        int w = two.count;
        if (!smallT && n <= 5) addThird(n, w);
        auto putBase = [&](int i, int &need) {
            auto [value, via] = two.list[i];
            auto use = [&](Item item) {
                if (item.op) need &= ~((1 << item.a) | (1 << item.b));
                for (int j = n; j < prep.ns; ++j)
                    if (prep.s[j].v == item.v) return j;
                return prep.append(item);
            };
            if (via.op) {
                int k = use(via);
                if (value.a == n) value.a = k;
                if (value.b == n) value.b = k;
            }
            if (!value.op) need &= ~(1 << value.a);
            return use(value);
        };
        auto put = [&](int i, int &need) {
            if (i < w) return putBase(i, need);
            PairRef r = refs[i];
            unsigned char a = putBase(r.l, need), b = putBase(r.r, need);
            return prep.append({two.list[i].it.v, a, b, r.op});
        };
        for (const auto &z : powers) {
            int i = two.lookup(z.base), j = z.offset ? two.lookup(abs(z.offset)) : 0;
            int k = z.divisor > 1 ? two.lookup(z.divisor) : 0;
            if (i < 0 || j < 0 || k < 0) continue;
            int need = mask;
            int a = put(i, need), b = put(j, need), c = put(k, need);
            if (!need) powerAnswer(z, a, b, c);
            prep.ns = n;
        }
        for (int i = n; i < two.count; ++i) {
            u32 d = two.list[i].it.v;
            if (d < (1u << (2 * n + 2))) continue;
            if (i >= w && d < 65536) continue;
            u32 r = initMod(d);
            if (!r) {
                int need = mask;
                int x = put(i, need);
                if (!need) record(x, 0, 0);
                prep.ns = n;
            }
            auto check = [&](u32 a, char sign) {
                int j = two.lookup(a);
                if (j < 0 || j == i || (sign == '+' && a >= curT)) return;
                int need = mask;
                int x = put(i, need), y = put(j, need);
                if (!need) record(x, y, sign);
                prep.ns = n;
            };
            check(r, '+');
            check(d - r, '-');
        }
    }

    // Enumerate shared prefix instructions in canonical order. Each set bit
    // in mask denotes a value still to be used by one of the two operands.
    void startDfs(int start, int mask, int levels, int minSize) {
        int n = prep.ns;
        if (prefixes < 0) return;
        if ((++prefixes & 63) == 0 && elapsed() > budget * (smallT ? .55 : .30)) {
            prefixes = -1;
            return;
        }
        if (n >= minSize && (smallT || !powers.empty() || n >= 4)) prepWide(mask);
        if (n >= max(5, minSize) && (mask & (mask - 1)) == 0) {
            u32 d = prep.s[n - 1].v;
            if (d >= 128 && initMod(d) == 0) record(n - 1, 0, 0);
        }
        if (n >= max(5, minSize) && __builtin_popcount((unsigned)mask) <= 2) {
            int unused = mask & ~(1 << (n - 1));
            u32 d = prep.s[n - 1].v;
            u32 r = d >= 128 ? initMod(d) : 0;
            for (int j = 0; j < n - 1; j++) {
                if (unused && unused != (1 << j)) continue;
                if (d >= 128) startMatch(n - 1, j, r);
                u32 a = prep.s[j].v;
                if (a >= 128) startMatch(j, n - 1, initMod(a));
            }
        }
        if (levels == 0) return;
        u32 tried[130];
        int count = 0;
        for (int i = start; i < n; i++)
            for (int j = i; j >= 0; j--) {
                int next = (mask & ~((1 << i) | (1 << j))) | (1 << n);
                if (__builtin_popcount((unsigned)next) > levels + 1) continue;
                unsigned char l = i, k = j;
                u32 x = prep.s[i].v, y = prep.s[j].v;
                if (x < y) {
                    swap(l, k);
                    swap(x, y);
                }
                auto go = [&](u32 z, char op) {
                    if (!z || z > CAP || (n > 2 && i == start && z < prep.s[n - 1].v)) return;
                    for (int b = 0; b < n; b++)
                        if (prep.s[b].v == z) return;
                    for (int b = 0; b < count; b++)
                        if (tried[b] == z) return;
                    tried[count++] = z;
                    prep.s[n] = {z, l, k, op};
                    ++prep.ns;
                    startDfs(i, next, levels - 1, minSize);
                    --prep.ns;
                };
                go(x + y, '+');
                go(x - y, '-');
                if (u64(x) * y <= CAP) go(x * y, '*');
                go(x / y, '/');
            }
    }

    void initStart(int depth) {
        prep = root;
        curT = root.t.approx();
        // Cover all shallow expression graphs before spending the rest
        // of the small-target budget on four shared instructions.
        startDfs(0, 0, min(depth, 3), 2);
        if (depth > 3) startDfs(0, 0, depth, 6);
        for (auto &v : startAt) {
            sort(v.begin(), v.end(), [](const Start &a, const Start &b) {
                return a.ratio != b.ratio ? a.ratio > b.ratio : a.key < b.key;
            });
            v.erase(unique(v.begin(), v.end(),
                           [](const Start &a, const Start &b) { return a.key == b.key; }),
                    v.end());
        }
    }

    double sizeEstimate() const { return 7. + 0.18 * log2(root.t.approx()); }

    // Expansion becomes more expensive as the constant pool grows. Estimate
    // cumulative work, then correct the rate using the time already spent.
    double work(double depth) const {
        double unit = 0.00018 + 0.00000065 * log2(root.t.approx());
        return unit * clamp(depth - 4., 0., 16.) + 0.000000074 * max(0., depth * depth * depth - 8000.);
    }

    bool diversifyPools = false;
    void beam(int width, double noise, double bias = 0) {
        double started = elapsed();
        int live = width;

        vector<State> layers[7];
        auto fullWidth = [&](int h) {
            int factor = h <= 13 ? 7 : h <= 19 ? 3 : 1;
            if (h <= 3) factor = 1;
            return min(live * factor, 6500);
        };
        int extraWidth = smallT ? 1 : 16;
        auto sizeAt = [&](int h) {
            if (h < 6) return fullWidth(h);
            return min(max(fullWidth(h), live * extraWidth), 5800);
        };
        for (int i = 0; i < 7; i++) q[i].reset(sizeAt(i));
        layers[0].push_back(root);
        jitter = noise;

        // Constants have more chances for reuse early in the search.
        double length = log2(root.t.approx()) / 5.5 + 7;
        for (int h = 0; h < MAXOPS + 8; h++) {
            double rest = max(0., length - h);
            double theta = clamp(bias * log2(1 + rest / (h + 4)), .1, 3.4);
            weights[h][0] = 1;
            if (h <= 12) theta *= .85;
            double w = exp2(-theta);
            for (int i = 1; i <= MAXS; i++) weights[h][i] = weights[h][i - 1] * w;
        }
        for (curDepth = 0; curDepth < min(MAXOPS, (int)best.size()); curDepth++) {
            int slot = curDepth % 7;
            auto &b = q[slot];
            auto &v = layers[slot];
            if (curDepth) {
                if (curDepth <= 12) {
                    auto &starts = startAt[curDepth];
                    for (int i = 0; i < (int)starts.size(); i++) {
                        auto &z = starts[i];
                        double rank = root.t.approx() / z.ratio * weights[curDepth][z.n];
                        if (rank > b.cutoff) break;
                        b.insert({rank * (1 + jitter * random01()), z.key, -i - 1, z.d, z.a, z.sign});
                    }
                }
                b.trim();
                v.clear();
                for (auto &c : b.v) {
                    int cost = 1 + bool(c.d.op) + bool(c.a.op) + bool(c.sign) + bool(c.aux.op) +
                               bool(c.auxB.op);
                    if (!c.d.v) cost = 1;
                    if (c.parent < 0) {
                        auto &z = startAt[curDepth][-c.parent - 1];
                        v.push_back(root);
                        v.back().ns = z.n;
                        copy(z.pool + 2, z.pool + z.n, v.back().s + 2);
                    } else
                        v.push_back(layers[(curDepth + 7 - cost) % 7][c.parent]);
                    State &s = v.back();
                    if (c.aux.op) s.append(c.aux);
                    if (c.auxB.op) s.append(c.auxB);
                    if (c.d.v)
                        s.push(c.d, c.a, c.sign);
                    else
                        s.append(c.a);
                }
            }
            if (!v.empty() && curDepth >= 9) {
                double now = elapsed(), left = max(0., budget - now);
                double finish =
                    .4 * sizeEstimate() + .6 * (curDepth + log2(v.front().t.approx()) / 5.6) + 1;
                double done = work(curDepth - 1);
                double rate = clamp((now - started) / (done * width), .65, 4.);
                double future = rate * max(0., work(finish) - done);
                if (live * future > left) {
                    live = max(1, int(.94 * left / future));
                }
                if (left < .03) live = min(live, 3);
                if ((int)v.size() > sizeAt(curDepth)) v.resize(sizeAt(curDepth));
            }
            activeWidth = fullWidth(curDepth);
            b.reset(sizeAt(curDepth + 7));
            for (curIdx = 0; curIdx < (int)v.size(); curIdx++) {
                if (timeout()) return;
                expand(v[curIdx]);
            }
        }
    }

    // Optimize the entire small-value prefix, including 64-bit products.
    // Mark every result used by the suffix before renumbering instructions.
    void simplify(Code &program, Clock::time_point end) {
        if (program.size() < 5 || program.size() > MAXOPS) return;
        Closure g;
        g.add(root.s[0].v);
        g.add(root.s[1].v);
        int ref[MAXOPS + 2] = {0, 1};
        int prefix = 0;
        for (auto op : program) {
            __uint128_t v = g.values[ref[op.i]];
            u64 y = g.values[ref[op.j]];
            if (op.c == '+') v += y;
            if (op.c == '-') v -= y;
            if (op.c == '*') v *= y;
            if (op.c == '/') v /= y;
            if (!v || v > Closure::LIMIT || g.n >= MAXS) break;
            ref[prefix + 2] = g.add(u64(v));
            prefix++;
        }
        if (prefix < 4) return;
        g.wanted = 3;
        if (prefix == int(program.size())) g.wanted |= 1ull << ref[prefix + 1];
        for (int i = prefix; i < int(program.size()); i++) {
            auto op = program[i];
            if (op.i < prefix + 2) g.wanted |= 1ull << ref[op.i];
            if (op.j < prefix + 2) g.wanted |= 1ull << ref[op.j];
        }
        g.graph();
        if (!g.feasible(prefix - 1) && !g.substitute(prefix - 1, true, end)) return;
        Code sol;
        g.id[0] = 0;
        g.id[1] = 1;
        for (int j = 0; j < g.budget; j++) {
            auto &e = g.edges[g.order[j]];
            sol.push_back({g.id[e.i], g.id[e.j], e.op});
            g.id[e.k] = int(sol.size()) + 1;
        }
        auto mapId = [&](int i) { return i < prefix + 2 ? g.id[ref[i]] : i - prefix + g.budget; };
        for (int i = prefix; i < int(program.size()); i++) {
            auto op = program[i];
            sol.push_back({mapId(op.i), mapId(op.j), op.c});
        }
        if (mapId(int(program.size()) + 1) == int(sol.size()) + 1 && sol.size() < program.size())
            program.swap(sol);
    }

    void refine() {
        // Stop between alternatives, always keeping a complete program.
        auto end = deadline + chrono::milliseconds(TIME_MS / 50);
        auto stop = [&]() { return Clock::now() >= end; };
        if (stop()) return;
        simplify(best, end);
        auto polish = [&](Code &code) {
            ChainSearch search;
            search.solve(code, root.s[0].v, root.s[1].v, stop);
        };
        if (!stop()) polish(best);
        for (auto &code : candidates) {
            if (stop()) return;
            if (code.size() > best.size() || code.size() < 12) continue;
            polish(code);
            if (code.size() < best.size()) best = code;
        }
        for (auto &code : candidates) {
            if (stop()) return;
            if (code.size() > best.size()) continue;
            simplify(code, end);
            if (code.size() < best.size()) best = code;
        }
    }

    void solve(u32 a, u32 b, const string &target) {
        budget = availableTime();
        deadline =
            Clock::now() + chrono::duration_cast<Clock::duration>(chrono::duration<double>(budget));
        root.t = Number(target);
        root.s[0] = {a, 0, 0, 0};
        root.s[1] = {b, 1, 0, 0};
        root.ns = 2;
        fallback(target);
        findPowers();
        if (target.size() <= 11) smallT = stoull(target);
        // A broad beam on smaller inputs can afford extra quotient shifts.
        broadSearch = !smallT && root.t.n <= 5;
        initStart(smallT ? 4 : 3);
        int w = smallT ? 75 : clamp(int(0.86 * (budget - elapsed()) / work(sizeEstimate())), 5, 320);
        // Mid-sized targets benefit from two different pruning rules.
        // The first pass retains more distinct operand sets for each residual.
        bool middle = !smallT && target.size() < 32;
        if (middle) w = w * 2 / 3;
        for (int attempt = 0; attempt < 5; attempt++) {
            double start = elapsed();
            double bias[] = {1.60, 2.0, 1.0, 1.3, 0.55};
            double noise[] = {0, 0.45, 1.4, 2, 0};
            if (middle) seed = 123;
            diversifyPools = middle && (attempt % 2 == 0);
            if (middle && attempt == 1)
                beam(w, 1.2, 1.0);
            else
                beam(w, noise[attempt], bias[attempt]);
            double end = elapsed(), remaining = budget - end;

            if (timeout() || best.size() <= 4) break;
            double mult = min(5., (middle ? .9 : .75) * remaining / max(.0001, end - start));
            if (mult < 0.10) break;
            w = min(smallT ? 6500 : 1350, max(5, int(w * mult)));
        }
        refine();
        cout << best.size() << '\n';
        for (Op op : best) cout << op.i << ' ' << op.c << ' ' << op.j << '\n';
    }
};
Solver solver;
} // namespace
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    u32 a, b;
    string t;
    if (cin >> a >> b >> t) solver.solve(a, b, t);
    return 0;
}
