const double TL = 9.0;

double foreseeCost = 0.52;
double directCost = 0.60;
double logCoeff;
double freedomBase = 0.25;
double freedom;
int maxd = 1000;
int ubs = 2;
int MaxBook = 5000;
int searchLen1 = 40;
int searchLen2 = 200;
double bookBase = 1.0;
double bookDiv = 200.0;

#include <bits/stdc++.h>
using namespace std;
#define F0(i,n) for (int i=0; i<n; i++)
#define FR(i,n) for (int i=n-1; i>=0; i--)
#define F1(i,n) for (int i=1; i<=n; i++)
#define CL(a,x) memset(x, a, sizeof(x));
#define SZ(x) ((int)x.size())
const int inf = 1000000009;
typedef pair<int, int> pii;
typedef long long ll;
#define PR(x) cerr << #x << "=" << x << endl

inline ll GetTSC() {
    ll lo, hi;
    asm volatile ("rdtsc": "=a"(lo), "=d"(hi));
    return lo + (hi << 32);
}
inline double GetSeconds() {
    return GetTSC() / 2.79e9;
}

const int MAX_RAND = 1 << 30;
struct Rand {
    ll x, y, z, w, o;
    Rand(ll seed) { reseed(seed); o = 0; }
    inline void reseed(ll seed) { x = 0x498b3bc5 ^ seed; y = 0; z = 0; w = 0;  F0(i, 10) mix(); }
    inline void mix() { ll t = x ^ (x << 11); x = y; y = z; z = w; w = w ^ (w >> 19) ^ t ^ (t >> 8); }
    inline ll rand() { mix(); return x & (MAX_RAND - 1); }
    inline int nextInt(int n) { return rand() % n; }
    inline int nextInt(int L, int R) { return rand()%(R - L + 1) + L; }
    inline int nextBool() { if (o < 4) o = rand(); o >>= 2; return o & 1; }
    double nextDouble() { return rand() * 1.0 / MAX_RAND; }
};
Rand my(2019);
double saveTime;
double t_o[20];
ll c_o[20];
void Init() {
    saveTime = GetSeconds();
    F0(i, 20) t_o[i] = 0.0;
    F0(i, 20) c_o[i] = 0;
}
double Elapsed() { return GetSeconds() - saveTime; }
void Report() {
    cerr << "-------------------------------------" << endl;
    cerr << "Elapsed time: " << Elapsed() << " sec" << endl;
    double total = 0.0; F0(i, 20) { if (t_o[i] > 0) cerr << "t_o[" << i << "] = " << t_o[i] << endl; total += t_o[i]; } cerr << endl; //if (total > 0) cerr << "Total spent: " << total << endl;
    F0(i, 20) if (c_o[i] > 0) cerr << "c_o[" << i << "] = " << c_o[i] << endl;
    cerr << "-------------------------------------" << endl;
}

// CONSTANTS
const int N = 1024;
const int MMaxBook = 10000;
const int B = 1000000000;
const int BDIGITS = 9;
typedef vector<ll> BigNum;
typedef pair<int, pii> Op;
string T;
int initial;
int stage2;
int bestScore, bestd, score, n, Num0, Num1;
ll divresult;
double bookCost[MMaxBook + 1], logCost[1<<18];
int its, itin, d;
set<int> booked, needs;
set<int> direct;
set<int> perfect;
set<int> foresee;
vector<Op> best, build;
vector<pii> bigs, smalls;
map<int, int> M;
vector<ll> nums;
const string HS = "+-*/";
enum Ops {
    PLUS, MINUS, MULT, DIV
};
struct Sol {
    int d;
    vector<int> inits;
    vector<int> bz, bu, bmd;
    double score;
    void Clear() {
        inits.clear();
        bz.clear();
        bu.clear();
        bmd.clear();
    }
};
const int SOLN = 40;
Sol sol, csol, bsol, cands[SOLN];
int solSteps;
void ConsiderSol() {
    int mx = 0;
    F0(i, SOLN) if (cands[i].score == sol.score) {
        cands[i] = sol;
        return;
    } else if (cands[i].score > cands[mx].score) {
        mx = i;
    }
    if (cands[mx].score > sol.score) cands[mx] = sol;
}

ll FromBig(BigNum& b) { ll ret = 0; for (int i = SZ(b)-1; i>=0; i--) ret = ret * B + b[i]; return ret; }
void Norm(BigNum& b) { while (SZ(b)>1 && b.back()==0) b.pop_back(); }
void AddOne(BigNum& b) {
    if (++b[0] == B) {
        b.push_back(0);
        int i = 0;
        while (b[i] == B) {
            b[i]=0;
            b[++i]++;
        }
        Norm(b);
    }
}
void SubOne(BigNum& b) {
    if (--b[0] < 0) {
        int i = 0;
        while (b[i] < 0) {
            b[i]+=B;
            b[++i]--;
        }
        Norm(b);
    }
}
int Mod(const BigNum& b, int m) {
    int ret = 0;
    for (int i = SZ(b)-1; i>=0; i--) ret = (ret * (ll)B + b[i]) % m;
    return ret;
}
BigNum Div(const BigNum& b, int m) {
    BigNum ret(SZ(b), 0);
    ll r = 0;
    for (int i = SZ(b)-1; i>=0; i--) {
        r += b[i];
        ret[i] = r / m;
        r = r % m * B;
    }
    Norm(ret);
    return ret;
}
void Print(BigNum& b) {
    for (int i = SZ(b)-1; i >= 0; i--) { cerr << b[i]; } cerr << endl;
}

ll Doit(ll x, ll y, int op) {
    if (x == 0 || y == 0) throw;
    if (op == PLUS) return x + y;
    if (op == MINUS) return x - y;
    if (op == MULT) return x * y;
    if (op == DIV) return x / y;
    return 0;
}

ll DoitAbs(ll x, ll y, int op) {
    if (x == 0 || y == 0) throw;
    if (op == PLUS) return x + y;
    if (op == MINUS) return abs(x - y);
    if (op == MULT) return x * y;
    if (op == DIV) return max(x, y) / min(x, y);
    return 0;
}

void AddNum(int num) {
    M[num] = SZ(nums);
    nums.push_back(num);
}

void PrintInfo() {
    PR(its);
    PR(itin);
    PR(SZ(perfect));
    PR(score);
    PR(its);
    PR(d);
    PR(SZ(bigs));
    PR(SZ(smalls));

    for (auto o : bigs) {
        cerr << HS[o.first] << o.second;
        if (o.first == MULT) {
            cerr << endl;
        }
        if (o.first != MULT) {
            cerr << "  ";
        }
    }
    cerr << endl << endl;

    for (auto o : smalls) {
        cerr << HS[o.first] << o.second;
        if (o.first == MULT) {
            cerr << endl;
        }
        if (o.first != MULT) {
            cerr << "  ";
        }
    }
    cerr << endl << endl;

    PR(SZ(build));
    PR(SZ(needs));

    cerr << endl;
}

vector<Op> Build(const set<int>& S, int& extras) {
    vector<Op> ret;
    int left = SZ(S);
    int at = 0;
    int addnew = 0;
    while (left) {
        while (at < SZ(nums)) {
            F0(i, at + 1) {
                F0(k, 8) {
                    ll z = (k < 4) ? Doit(nums[i], nums[at], k) : Doit(nums[at], nums[i], k^4);
                    if (S.count(z) && !M.count(z)) {
                        left--;
                        if (k < 4) {
                            ret.push_back(make_pair(k, pii(i, at)));
                        } else {
                            ret.push_back(make_pair(k^4, pii(at, i)));
                        }
                        AddNum(z);
                    }
                }
            }
            at++;
        }
        if (left) {
            extras--;
            if (extras <= 0) {
                break;
            }
            // find connection
            int cand = -1;
            ll addextra = -1;
            F0(its, 10 * n) {
                int i = my.nextInt(SZ(nums));
                int j = my.nextInt(SZ(nums));
                int k = my.nextInt(4);
                ll z = DoitAbs(nums[i], nums[j], k);
                if (z <= B && z != 0 && !M.count(z)) {
                    if (z <= MaxBook && direct.count(z)) cand = z;
                    F0(x, SZ(nums)) F0(k2, 4) {
                        ll y = DoitAbs(nums[x], z, k2);
                        if (S.count(y) && !M.count(y)) {
                            addextra = z;
                            break;
                        }
                    }
                }
                if (addextra != -1) break;
            }
            if (addextra == -1) {
                if (cand != -1 && my.nextInt(2) == 0) {
                    addextra = cand;
                } else {
                    int mul = 0;
                    if (addnew>0 && addnew<500) mul = my.nextInt(2);
                    if (!mul) addnew++; else addnew*=2;
                    addextra = addnew;
                }
            }

            if (!M.count(addextra)) {
                int added = 0;
                F0(i, SZ(nums)) if (!added) F0(j, SZ(nums)) if (!added) F0(k, 4) if (Doit(nums[i], nums[j], k) == addextra) {
                    ret.push_back(make_pair(k, pii(i, j)));
                    added = 1;
                    break;
                }
                if (!added) {
                    throw;
                }
                AddNum(addextra);
            } else extras++;
        }
    }
    //cerr << endl;
    return ret;
}

void Book(int x) {
    if (x >= 1 && x <= MaxBook) bookCost[x] = 0.0;
    if (foresee.count(x)) {
        perfect.insert(x);
        foresee.erase(x);
        for (int y : perfect) {
            F0(k, 4) {
                ll z = DoitAbs(x, y, k);
                if (z >= 1 && z <= MaxBook && !perfect.count(z)) {
                    foresee.insert(z);
                    if (!booked.count(z)) bookCost[z] = foreseeCost;
                }
            }
        }
    }

    booked.insert(x);
    direct.erase(x);
    for (int y : booked) {
        F0(k, 4) {
            ll z = DoitAbs(x, y, k);
            if (z >= 1 && z <= MaxBook && !booked.count(z)) {
                direct.insert(z);
                if (!foresee.count(z)) bookCost[z] = directCost;
            }
        }
    }
}
inline double F2(int v) {
    return v > MaxBook ? 1000.0 : bookCost[v];
}

void ProcessBigs(BigNum& Y) {
    F1(v, MaxBook) {
        bookCost[v] = bookBase + v / bookDiv;
    }

    booked.clear();
    direct.clear();
    perfect.clear();
    foresee.clear();
    foresee.insert(Num0); foresee.insert(Num1);
    Book(Num0); Book(Num1); Book(d);

    if (stage2) {
        for (int x : csol.inits) Book(x);
    } else {
        vector<int> nn{Num0, Num1};
        ll z = 0;
        while (z < 1 || z > MaxBook) {
            int i1 = my.nextInt(SZ(nn));
            int i2 = my.nextInt(SZ(nn));
            int k = my.nextInt(4);
            z = DoitAbs(nn[i1], nn[i2], k);
        }
        nn.push_back(z);
        Book(z);
        if (!initial) sol.inits.push_back(z);

        while (my.nextInt(2)) {
            ll z = 0;
            while (z < 1 || z > MaxBook) {
                int i1 = my.nextInt(SZ(nn));
                int i2 = my.nextInt(SZ(nn));
                int k = my.nextInt(4);
                z = DoitAbs(nn[i1], nn[i2], k);
            }
            Book(z);
            if (!initial) sol.inits.push_back(z);
        }
    }

    int stepId = 0;
    while (SZ(Y) > 1 || Y[0] >= 1000000) {
        if (1) {
            double bv = 1e9;
            int bz = -1;
            int bu = -1;
            int bmd = -1;

            if (stage2 && stepId < solSteps) {
                bz = csol.bz[stepId];
                bu = csol.bu[stepId];
                bmd = csol.bmd[stepId];
                stepId++;
            } else {
                if (!initial) {
                    int st = my.nextInt(d) + 9;
                    for (int range = st + searchLen1; range >= st; range--) if (range <= d && range <= MaxBook) {
                        int z = range;
                        int md = Mod(Y, z);
                        if (md != 0) {
                            int g = __gcd(z, md);
                            if (g <= 10) continue;
                            z = g;
                        }
                        double baseav = 1.0 - logCost[z] + bookCost[z];
                        if (baseav > bv) continue;

                        double av = baseav;
                        //if (!initial) cerr << 0 << " " << z << " " << av << endl;
                        double mult = (1.0 + my.nextDouble() * freedom);
                        av = av * mult;
                        if (my.nextInt(16) == 0) av += 100.0;

                        if (av < bv) {
                            bv = av;
                            bz = z;
                            bu = 0;
                            bmd = 0;
                        }
                    }
                }

                if (!initial) {
                    auto it = direct.end();
                    int iters = 0;
                    while (it != direct.begin()) {
                        it--;
                        if (!initial && iters++ > searchLen2) break;
                        int z = *it;
                        if (z >= 5 && z <= MaxBook) {
                            double baseav = 1.0 - logCost[z] + bookCost[z];
                            if (baseav > bv) continue;
                            int md = Mod(Y, z);
                            int ub1 = md == 0 ? 0 : -ubs;
                            int ub2 = md == 0 ? 0 : ubs-1;
                            for (int u = ub1; u <= ub2; u++) {
                                double av = baseav;
                                if (md) {
                                    av += 1.0; // another move
                                    int rmd = abs(md + u * z);
                                    av += F2(rmd);
                                }
                                double mult = (1.0 + my.nextDouble() * freedom);
                                //if(!initial) cerr << md << " " << z << " " << av << endl;
                                av = av * mult;
                                if (my.nextInt(16) == 0) av += 100.0;
                                if (av < bv) {
                                    bv = av;
                                    bz = z;
                                    bu = u;
                                    bmd = md;
                                }
                            }
                        }
                    }
                }
                if (1) {
                    auto it = booked.end();
                    int iters = 0;
                    while (it != booked.begin()) {
                        it--;
                        if (!initial && iters++ > searchLen2) break;
                        int z = *it;
                        if (z >= 5 && z <= MaxBook && (!initial || z == d)) {
                            double baseav = 1.0 - logCost[z] + bookCost[z];
                            // best case scenario
                            //
                            if (baseav > bv) continue;
                            int md = Mod(Y, z);
                            int ub1 = md == 0 ? 0 : -2;
                            int ub2 = md == 0 ? 0 : 1;
                            for (int u = ub1; u <= ub2; u++) {
                                double av = baseav;
                                if (md) {
                                    av += 1.0; // another move
                                    int rmd = abs(md + u * z);
                                    av += F2(rmd);
                                }
                                double mult = (1.0 + my.nextDouble() * freedom);
                                //if(!initial) cerr << md << " " << z << " " << av << endl;
                                av = av * mult;
                                if (my.nextInt(16) == 0) av += 100.0;
                                if (av < bv) {
                                    bv = av;
                                    bz = z;
                                    bu = u;
                                    bmd = md;
                                }
                            }
                        }
                    }
                }
            }

            if (!initial) {
                sol.bu.push_back(bu);
                sol.bz.push_back(bz);
                sol.bmd.push_back(bmd);
            }

            //if (!initial) cerr << endl << endl;
            Y = Div(Y, bz);
            Book(bz);
            if (bmd) {
                bigs.push_back(pii(bu < 0 ? MINUS : PLUS, abs(bmd+bu*bz)));
                Book(abs(bmd+bu*bz));
            }
            while (bu < 0) AddOne(Y), bu++;
            while (bu > 0) SubOne(Y), bu--;
            bigs.push_back(pii(MULT, bz));
        }
    }
}

void ProcessSmalls(ll& y) {
    while (1) {
        if (y <= d) break;

        if (foresee.count(y) || booked.count(y)) {
            return;
        } else {
            if (direct.count(y)) {
                //if (my.nextInt(16))
                return;
            }
        }

        if (1) {
            double bv = 1e9;
            int bz = -1;
            int bu = -1;
            int bmd = -1;

            if (!initial) {
                int st = my.nextInt(d) + 9;
                for (int range = st + searchLen1; range >= st; range--) if (range <= d && range <= MaxBook && range <= y) {
                    int z = range;
                    int md = y % z;
                    int dv = y / z;
                    if (md != 0) {
                        int g = __gcd(z, md);
                        if (g <= 10) continue;
                        z = g;
                    }
                    double baseav = 1.0 + bookCost[z];
                    if (z == dv || booked.count(dv));
                    else {
                        if (dv <= MaxBook) baseav += bookCost[dv] + logCost[dv];
                        else baseav += logCoeff * log(dv);
                    }
                    if (baseav > bv) continue;

                    double av = baseav;
                    //if (!initial) cerr << 0 << " " << z << " " << av << endl;
                    double mult = (1.0 + my.nextDouble() * freedom);
                    av = av * mult;
                    if (my.nextInt(16) == 0) av += 100.0;

                    if (av < bv) {
                        bv = av;
                        bz = z;
                        bu = 0;
                        bmd = 0;
                    }
                }
            }

            if (!initial) {
                auto it = direct.end();
                int iters = 0;
                while (it != direct.begin()) {
                    it--;
                    if (!initial && iters++ > searchLen2) break;
                    int z = *it;
                    if (z >= 5 && z <= MaxBook) {
                        double baseav = 1.0 + bookCost[z];
                        if (baseav > bv) continue;
                        int md = y % z;
                        int ub1 = md == 0 ? 0 : -ubs;
                        int ub2 = md == 0 ? 0 : ubs-1;
                        for (int u = ub1; u <= ub2; u++) {
                            int dv = y / z - u;
                            if (dv <= 0) continue;
                            double av = baseav;
                            if (md) {
                                av += 1.0; // another move
                                int rmd = abs(md + u * z);
                                av += F2(rmd);
                            }
                            if (dv <= MaxBook) av += bookCost[dv] + logCost[dv];
                            else av += logCoeff * log(dv);

                            double mult = (1.0 + my.nextDouble() * freedom);
                            //if(!initial) cerr << md << " " << z << " " << av << endl;
                            av = av * mult;
                            if (my.nextInt(16) == 0) av += 100.0;
                            if (av < bv) {
                                bv = av;
                                bz = z;
                                bu = u;
                                bmd = md;
                            }
                        }
                    }
                }
            }
            if (1) {
                auto it = booked.end();
                int iters = 0;
                while (it != booked.begin()) {
                    it--;
                    if (!initial && iters++ > searchLen2) break;
                    int z = *it;
                    if (z >= 5 && z <= MaxBook) {
                        double baseav = 1.0 + bookCost[z];
                        //if (baseav > bv) continue;
                        int md = y % z;
                        int ub1 = md == 0 ? 0 : -ubs;
                        int ub2 = md == 0 ? 0 : ubs-1;
                        for (int u = ub1; u <= ub2; u++) {
                            int dv = y / z - u;
                            if (dv <= 0) continue;
                            double av = baseav;
                            if (md) {
                                av += 1.0; // another move
                                int rmd = abs(md + u * z);
                                av += F2(rmd);
                            }
                            if (dv <= MaxBook) av += bookCost[dv] + logCost[dv];
                            else av += logCoeff * log(dv);

                            double mult = (1.0 + my.nextDouble() * freedom);
                            //if(!initial) cerr << md << " " << z << " " << av << endl;
                            av = av * mult;
                            if (my.nextInt(16) == 0) av += 100.0;
                            if (av < bv) {
                                bv = av;
                                bz = z;
                                bu = u;
                                bmd = md;
                            }
                        }
                    }
                }
            }

            y /= bz;
            Book(bz);
            if (bmd) {
                smalls.push_back(pii(bu < 0 ? MINUS : PLUS, abs(bmd+bu*bz)));
                Book(abs(bmd+bu*bz));
            }
            while (bu < 0) y++, bu++;
            while (bu > 0) y--, bu--;
            smalls.push_back(pii(MULT, bz));
        }
    }
}

void LastStep() {
    needs.clear();
    if (!M.count(divresult)) needs.insert(divresult);
    for (pii p : bigs) if (!M.count(p.second)) needs.insert(p.second);
    for (pii p : smalls) if (!M.count(p.second)) needs.insert(p.second);

    score = SZ(bigs) + SZ(smalls) + SZ(needs);
    if (score >= bestScore) {
        return;
    }

    int lw = bestScore - score;
    itin++;
    auto M0 = M;
    int sz0 = SZ(nums);
    build = Build(needs, lw);

    if (!initial)
    F0(at, bestScore - score - 1)
    if (lw <= 0) {
        M = M0;
        nums.resize(sz0);
        lw = bestScore - score;
        build = Build(needs, lw);
    }
    if (lw <= 0) return;
    score = SZ(bigs) + SZ(smalls) + SZ(build);
    if (score >= bestScore) {
        return;
    }

    //if (!initial) PrintInfo();
    best = build;
    reverse(smalls.begin(), smalls.end());
    reverse(bigs.begin(), bigs.end());
    int last = M[divresult];
    for (pii p : smalls) {
        best.push_back(make_pair(p.first, pii(last, M[p.second])));
        last = SZ(best) + 1;
    }
    for (pii p : bigs) {
        best.push_back(make_pair(p.first, pii(last, M[p.second])));
        last = SZ(best) + 1;
    }

    if (!initial) bsol = sol;
    bestScore = score;
    bestd = d;
}

void SolveBig() {
    logCoeff = 0.45 - (0.45 - 0.35) * (n - 4) / 96;
    F1(i, MaxBook + 1) logCost[i] = log(i) * logCoeff;
    bestd = -1;
    BigNum X;
    for (int i = SZ(T) - 1; i >= 0; i -= BDIGITS) {
        int x = 0;
        for (int j = i - BDIGITS + 1; j <= i; j++) if (j >= 0) x = x * 10 + T[j] - '0';
        X.push_back(x);
    }

    freedom = 0.0;
    initial = true;
    its = itin = 0;
    for (d = 20; d <= maxd; d+=10) {
        M.clear();
        nums.clear();
        AddNum(Num0);
        AddNum(Num1);
        bigs.clear();
        smalls.clear();
        sol.Clear();

        BigNum Y = X;
        ProcessBigs(Y);

        ll y = FromBig(Y);
        ProcessSmalls(y);
        divresult = y;

        LastStep();
    }

    freedom = freedomBase;
    initial = false;
    while (Elapsed() < TL*0.6) {
        for (d = bestd - 40; d <= bestd + 40; d++) if (d >= 20 && d <= maxd) {
            if (Elapsed() > TL*0.6) break;
            its++;

            M.clear();
            nums.clear();
            AddNum(Num0);
            AddNum(Num1);
            smalls.clear();
            bigs.clear();
            sol.Clear();
            sol.d = d;

            BigNum Y = X;
            ProcessBigs(Y);

            sol.score = SZ(bigs) + SZ(booked) - SZ(perfect) * 0.16 + logCoeff * log(Y[0]);
            ConsiderSol();

            ll y = FromBig(Y);
            ProcessSmalls(y);
            divresult = y;

            LastStep();
        }
    }

    if (n >= 7) {
        stage2 = 1;
        while (Elapsed() < TL) {
            //F0(i, SOLN) cerr << cands[i].score << " "; cerr << bsol.score << endl;
            csol = bsol;
            while (my.nextInt(4) || sol.score > 1e5) {
                csol = cands[my.nextInt(SOLN)];
            }
            if (csol.bu.empty()) continue;
            solSteps = my.nextInt(SZ(csol.bu)) + 1;
            d = csol.d;

            M.clear();
            nums.clear();
            AddNum(Num0);
            AddNum(Num1);
            smalls.clear();
            bigs.clear();
            sol.Clear();
            sol.d = d;

            BigNum Y = X;
            ProcessBigs(Y);

            sol.score = SZ(bigs) + SZ(booked) - SZ(perfect) * 0.16 + logCoeff * log(Y[0]);
            ConsiderSol();

            ll y = FromBig(Y);
            ProcessSmalls(y);
            divresult = y;

            LastStep();
        }
    }

    PR(its);
    PR(itin);
}

vector<Op> Constr(vector<ll> targets, ll t) {
    vector<Op> ret;
    set<ll> need(targets.begin(), targets.end());
    need.erase(Num0); need.erase(Num1);
    vector<ll> v = {Num0, Num1};
    while (need.count(t)) {
        F0(i, SZ(v)) F0(j, SZ(v)) F0(k, 4) {
            ll x = Doit(v[i], v[j], k);
            if (need.count(x)) {
                ret.push_back(make_pair(k, pii(i, j)));
                need.erase(x);
                v.push_back(x);
            }
         }
    }
    return ret;
}

ll a[1000], mask[1000], pc[1000], an;
void SolveSmall() {
    ll t = 0;
    F0(i, SZ(T)) t = t * 10 + T[i] - '0';

    a[0] = Num0;
    a[1] = Num1;
    mask[0] = 1;
    mask[1] = 2;
    an = 2;
    while (Elapsed() < TL) {
        for (an = 2; an < 20; an++) {
            int i1 = my.nextInt(an), i2 = my.nextInt(an);
            int k = my.nextInt(4);
            a[an] = DoitAbs(a[i1], a[i2], k);
            if (a[an] == 0 || abs(a[an]) >= 1000000000) {
                an--;
                continue;
            }
            mask[an] = mask[i1] | mask[i2] | (1LL << an);
            pc[an] = __builtin_popcountll(mask[an]);
            if (pc[an] - 2 >= bestScore - 1) {
                an--;
                continue;
            }
        }
        F0(i, an) F0(j, i + 1) F0(k, 4) if (DoitAbs(a[i], a[j], k) == t) {
            ll mm = mask[i] | mask[j];
            int pc = __builtin_popcountll(mm) + 1;
            if (pc - 2 < bestScore) {
                vector<ll> targets;
                F0(i, an) if ((1LL<<i)&mm) {
                    targets.push_back(a[i]);
                }
                targets.push_back(t);
                best = Constr(targets, t);
                bestScore = SZ(best);
            }
        }
    }
}

struct NumberCreator {
vector<string> findSolution(int _Num0, int _Num1, string _T)
{
    Init();
    Num0 = _Num0; Num1 = _Num1; T = _T; n = SZ(T);
    PR(Num0); PR(Num1); PR(n); PR(T);
    bestScore = inf;
    bsol.score = 1e9;
    F0(i, SOLN) cands[i].score = 1e9;

    SolveBig();
    if (n <= 6) SolveSmall();

    vector<string> ret;
    for (Op o : best) {
        ret.push_back(to_string(o.second.first) + " " + HS[o.first] + " " + to_string(o.second.second));
    }

    if (n <= 0) {
        vector<ll> values(SZ(best) + 2);
        values[0] = Num0;
        values[1] = Num1;
        int k = 2;
        for (Op o : best) {
            cerr << ret[k - 2] << " " << k << "=";
            values[k++] = Doit(values[o.second.first], values[o.second.second], o.first);
            cerr << values[k - 1] << endl;
        }
    }

    //if (Elapsed() > TL + 0.1) throw;
    //PR(bestScore);
    //Report();
    return ret;
}};



























void RunCustom() {
    NumberCreator obj;
    vector<int> ds;
    F0(k, 100) {
        int n = 7;
        string s;
        int num1 = rand()%999+1, num2 = rand()%999+1;
        F0(i, n) if (i == 0) s += rand()%9+'1'; else s += rand()%10+'0';
        obj.findSolution(num1, num2, s);
        ds.push_back(bestd);
    }
    int sum = 0;
    for (int x : ds) {
        cerr << x << " ";
        sum += x;
    }
    PR(sum / SZ(ds));
    exit(0);
}

void RunVis() {
    NumberCreator nc;
    int Num0;
    int Num1;
    string T;
    cin >> Num0;
    cin >> Num1;
    cin >> T;

    vector<string> ret = nc.findSolution(Num0,Num1,T);
    cout << ret.size() << endl;
    for (int i = 0; i < (int)ret.size(); ++i)
        cout << ret[i] << endl;
    cout.flush();
}

int main(/*int argc, char* argv[]*/) {
#ifdef RED
    auto x = freopen("log.txt", "w", stderr); (void)x;
#endif
    //(void)argv; if (argc > 1) RunCustom();
    //NumberCreator().findSolution(5, 10, "100");
    //NumberCreator().findSolution(275, 547, "745018548837003497175777382287997244915652471763081726363068368337605542281599168241543523761"); exit(0);
    RunVis();

    return 0;
}
