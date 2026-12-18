// MM113 - NumberCreator
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
using namespace std;
using u32 = uint32_t;
using u64 = uint64_t;
using Clock = chrono::steady_clock;
#ifndef TIME_MS
#define TIME_MS 930
#endif

namespace {
constexpr int MAXOPS = 160;
constexpr int MAXS = 48;
constexpr int MAXV = 2*MAXS*(MAXS+1)+16;
constexpr u32 CAP = 1000000000;
struct Number {
    u32 w[11] = {};
    int n = 1;
    Number() = default;
    Number(const string &s) {
        for (char ch:s) {
            u64 carry=ch-'0';
            for(int i=0;i<n;i++){
                carry+=10ull*w[i]; w[i]=u32(carry); carry>>=32;
            }
            if(carry) w[n++]=u32(carry);
        }
    }
    double approx() const {
        return n==1 ? w[0] : ldexp(double((u64(w[n-1])<<32)+w[n-2]),32*(n-2));
    }
    u32 mod(u32 d) const {
        u64 x=w[n-1];
        for(int i=n-2;i>=0;--i){
            x=(x<<32)|w[i];
            x%=d;
        }
        return n==1?u32(x)%d:u32(x);
    }
    // The caller has checked that the division has zero remainder.
    Number reduce(int r, u32 d) const {
        Number a = *this;
        if(r) {
            int64_t v=int64_t(a.w[0])-r; a.w[0]=u32(v); v>>=32;
            int i=1;
            while(v && i<n){v+=a.w[i];a.w[i++]=u32(v);v>>=32;}
            if(v) a.w[a.n++]=u32(v);
        }
        u64 t=0;
        for(int i=a.n-1;i>=0;--i) {
            t=(t<<32)|a.w[i];
            a.w[i]=u32(t/d);t%=d;
        }
        while(a.n>1 && !a.w[a.n-1])--a.n;
        return a;
    }
};
struct Op {
    int i,j; char c;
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
struct State {
    Number t;
    Item s[MAXS];
    Factor back[MAXOPS];
    int ns=0, nb=0;
    int append(Item it) {
        if (!it.op) return it.a;
        s[ns]=it;
        return ns++;
    }
    void push(Item d, Item a, char sign) {
        auto &step=back[nb++];
        step.mult=append(d);
        step.add=append(a);
        step.sign=sign;
        t=t.reduce(sign=='-'?-int(a.v):int(a.v), d.v);
    }
};
struct Pool {
    static constexpr int H=1<<13;
    int size=0;
    Item data[MAXV];
    int slot[H]={},mark[H]={};
    int stamp=0;
    static int hash(u32 v) {return (v*0x9e3779b9u)>>(32-13);}
    inline int find(u32 v)const {
        int h=hash(v);
        while(mark[h]==stamp) {
            int p=slot[h];
            if(data[p].v==v) return p;
            h=(h+1)&(H-1);
        }
        return -1;
    }
    inline void add(u32 v,int i,int j,char op){
        if(!v || v>CAP)return;
        int h=hash(v);
        while(mark[h]==stamp) {
            if(data[slot[h]].v==v) return;
            h=(h+1)&(H-1);
        }
        mark[h]=stamp;slot[h]=size;
        data[size++]={v,(unsigned char)i,(unsigned char)j,op};
    }
    void build(const State& st) {
        size=0; ++stamp;
        int n=st.ns;
        for(int i=0;i<n;i++) add(st.s[i].v,i,0,0);
        if (n>=MAXS-1)return;
        for(int i=0;i<n;i++) {
            for(int j=0;j<=i;j++) {
                int l=i,r=j;
                u32 x=data[i].v, y=data[j].v;
                if(x<y){swap(x,y);swap(l,r);}
                add(x+y,l,r,'+');
                add(x-y,l,r,'-');
                if(u64(x)*y<=CAP)add(x*y,l,r,'*');
                add(x/y,l,r,'/');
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
    bool operator<(const Candidate& b)const {return rank < b.rank;}
};
struct Beam {
    vector<Candidate> v;
    vector<Candidate> out;
    double cutoff;
    int width;
    static constexpr size_t HASH=1<<15;
    u64 seen[HASH]={};
    void reset(int w){
        v.clear();width=w;cutoff=1e200;
    }
    void trim(){
        if(v.empty())return;
        sort(v.begin(),v.end());
        out.clear();
        memset(seen,0,sizeof(seen));
        for(auto &c:v){
            auto &entry=seen[(c.key*0x9e3779b97f4a7c15ull)>>(64-15)];
            if(entry==c.key)continue;
            entry=c.key;
            out.push_back(c);
            if((int)out.size()==width)break;
        }
        v.swap(out);
        if((int)v.size()>=width)cutoff=v.back().rank;
    }
    void insert(Candidate c) {
        if(c.rank>=cutoff)return;
        v.push_back(c);
        if((int)v.size()>=width*4)trim();
    }
};

struct Solver {
    Clock::time_point deadline;
    double elapsed()const {return TIME_MS*0.001+chrono::duration<double>(Clock::now()-deadline).count();}
    bool timeout()const {return Clock::now()>=deadline;}
    Code best;
    u32 seed=123;
    u32 rng() {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
    double random01(){return rng()*0x1p-32;}
    Pool p;
    Beam q[5];
    State root;
    long long visited=0;
    // Construct generic fallback with decimal digits
    void fallback(const string& text){
        auto add=[&](int i,char c,int j){ best.push_back({i,j,c}); return (int)best.size()+1;};
        int digits[11]; digits[1]=add(0,'/',0);
        digits[0]=add(0,'-',0);
        for(int i=2;i<=10;i++) digits[i]=add(digits[i-1],'+',digits[1]);
        int cur=digits[text[0]-'0'];
        for(size_t i=1;i<text.size();i++){
            cur=add(cur,'*',digits[10]);
            if(text[i]!='0')cur=add(cur,'+',digits[text[i]-'0']);
        }
    }
    void answer(const State& st,Item a,Item b={},char op=0) {
        Code sol;
        auto add=[&](int i,char c,int j){sol.push_back({i,j,c}); return int(sol.size())+1;};
        auto emit=[&](Item i){return i.op?add(i.a,i.op,i.b):int(i.a);};
        for(int i=2;i<st.ns;i++)emit(st.s[i]);
        int cur=emit(a);
        if(op){
            int k=emit(b);cur=add(cur,op,k);
        }
        for(int i=st.nb-1;i>=0;--i){
            auto f=st.back[i];
            cur=add(cur,'*',f.mult);
            if(f.sign)cur=add(cur,f.sign,f.add);
        }
        // Discard unused preparations.
        vector<int> used(sol.size()+2);
        used[cur]=1;
        for(int i=int(sol.size())-1;i>=0;i--)if(used[i+2]){
            used[sol[i].i]=1;used[sol[i].j]=1;
        }
        used[0]=0;used[1]=1;
        int cnt=0;
        for(int i=0;i<(int)sol.size();i++)if(used[i+2]){
            sol[cnt]={used[sol[i].i],used[sol[i].j],sol[i].c};
            used[i+2]=cnt+2;cnt++;
        }
        sol.resize(cnt);
        if(sol.size()<best.size()) {
            best=sol;
#ifdef LOCAL
            cerr<<elapsed()<<"s: "<<cnt<<" steps ("<<st.ns<<" pool, "<<st.nb<<" factors)\n";
#endif
        }
    }
    // Finish directly from one or two values in the one-step closure.
    int direct(const State &st,int depth) {
        if(st.t.n>1)return 100;
        u32 x=st.t.w[0];
        int pos=p.find(x);
        if(pos>=0){
            answer(st,p.data[pos]);
            return int(p.data[pos].op!=0);
        }
        int limit=min(4,int(best.size())-depth);
        if(limit<3)return 100;
        for(int i=0;i<p.size;i++){
            if(i>=st.ns && limit<=3)break;
            u32 a=p.data[i].v;
            auto check=[&](u32 val,char op,bool rev=false){
                int j=p.find(val);
                if(j<0)return;
                int cost=1+(i>=st.ns)+(j>=st.ns);
                if(cost<limit){
                    limit=cost;
                    answer(st,p.data[rev?j:i],p.data[rev?i:j],op);
                }
            };
            if(a<x)check(x-a,'+');
            if(a>x)check(a-x,'-');
            if(a<=CAP && x<=CAP-a)check(a+x,'-',true);
            if(x%a==0)check(x/a,'*');
            if(limit==2)break;
        }
        return limit==4?100:limit;
    }

    int curDepth=0, curIdx=0;
    int curSize=0;
    u64 low;
    double curT=0, jitter=0, bonus=0;
    double weights[MAXS+1];
    u64 curHash=0;
    void push(int cost, Item d, Item a, char sign){
        int h=curDepth+cost;
        if(h>=(int)best.size()||h>=MAXOPS)return;
        auto &b=q[h%5];
        double score=(curT-(sign=='-'?-double(a.v):double(a.v)))/d.v;
        double metric=score*weights[curSize+bool(d.op)+bool(a.op)];
        if(score<=0 || metric>=b.cutoff)return;
        if(jitter>0)metric*=1+jitter*random01();
        if(metric>=b.cutoff)return;
        u64 key;
        memcpy(&key,&score,8);
        int shift=__builtin_ctz(d.v);
        u32 odd=d.v>>shift, x=(3*odd)^2;
        x*=2-odd*x; x*=2-odd*x; x*=2-odd*x;
        u32 fingerprint=u32((low-(sign=='-'?-int(a.v):int(a.v)))>>shift)*x;
        key=(key>>4)^u64(fingerprint)*0x7f4a7c15u;
        b.insert({metric,key,curIdx,d,a,sign});
    }
    void expand(const State& st) {
        ++visited;
        p.build(st);
        int n=st.ns;
        curT=st.t.approx();
        if(direct(st,curDepth)<=2 || int(best.size())<=curDepth+2)return;
        curHash=st.t.w[0];
        low=(u64(st.t.w[1])<<32)|st.t.w[0];
        curSize=n;
        if(st.ns<6) {
            auto &b=q[(curDepth+1)%5];
            for(int i=n;i<p.size;i++){
                Item a=p.data[i];
                double qv=curT*(1.0+random01())*weights[n+1];
                if(qv<b.cutoff)
                    b.insert({qv,curHash+u64(a.v)*0xf00d123ull+st.s[n-1].v,curIdx,{},a,0});
            }
        }
        double threshold[5];
        for(int k=1;k<=4;k++)threshold[k]=max(0.,(curT-CAP)*weights[min(MAXS,n+min(k-1,2))]/q[(curDepth+k)%5].cutoff);
        for(int i=0;i<p.size;i++){
            Item d=p.data[i];
            u32 v=d.v;
            bool nd=i>=n;
            if(v<2 || v>curT || v<threshold[1+nd])continue;
            u32 r=st.t.mod(v);
            if(!r)push(1+nd,d,{},0);
            if(v<threshold[2+nd])continue;
            u32 neg=v-r;
            for(int j=0;j<n;j++) {
                u32 a=p.data[j].v;
                u32 rem=a%v;
                if(rem==r && a<curT)push(2+nd+(j>=n),d,p.data[j],'+');
                if(rem==neg)push(2+nd+(j>=n),d,p.data[j],'-');
            }
            if(v<threshold[3+nd] || (nd && v<1500) || (v<16 && n>=7))continue;
            if(!nd && (v<10000 || n<7)) {
                for(int j=n;j<p.size;j++) {
                    u32 a=p.data[j].v;
                    u32 rem=a%v;
                    if(rem==r && a<curT)push(3,d,p.data[j],'+');
                    if(rem==neg)push(3,d,p.data[j],'-');
                }
            } else {
                // For a large multiplier, look up likely congruent corrections directly.
                for(u32 j=0;j<=min(u32(4),CAP/v);j++){
                    int k=p.find(j*v+r);
                    if(k>=n && p.data[k].v<curT && k!=i)push(3+nd,d,p.data[k],'+');
                    k=p.find(j*v+neg);
                    if(k>=n && k!=i)push(3+nd,d,p.data[k],'-');
                }
            }
        }
    }
    void beam(int width,double noise,double bias=0) {
        long long prev=visited;
        vector<State> layers[5];
        for(auto &b:q)b.reset(width);
        layers[0].push_back(root);
        jitter=noise;
        bonus=bias;
        for(int i=0;i<=MAXS;i++)weights[i]=exp2(-i*bonus);
        for(curDepth=0; curDepth<min(MAXOPS,(int)best.size());curDepth++){
            int slot=curDepth%5;
            auto &b=q[slot];
            auto &v=layers[slot];
            if(curDepth) {
                b.trim(); v.clear();
                for(auto &c:b.v){
                    int cost=1+bool(c.d.op)+bool(c.a.op)+bool(c.sign);
                    if(!c.d.v)cost=1;
                    State &par=layers[(curDepth+5-cost)%5][c.parent];
                    v.push_back(par);
                    State &s=v.back();
                    if(c.d.v)s.push(c.d,c.a,c.sign);
                    else s.append(c.a);
                }
            }
            b.reset(width);
            for(curIdx=0;curIdx<(int)v.size();curIdx++){
                if(timeout())return;
                expand(v[curIdx]);
            }
#ifdef LOG_BEAM
            if(!v.empty())cerr<<curDepth<<" size "<<v.size()<<" t "<<log2(v[0].t.approx())<<" m "<<v[0].ns<<" time "<<elapsed()<<endl;
#endif
        }
        (void)prev;
#ifdef LOCAL
        cerr<<"w="<<width<<" expanded "<<visited-prev<<" t="<<elapsed()<<endl;
#endif
    }
    void solve(u32 a,u32 b,const string& target) {
        deadline=Clock::now()+chrono::milliseconds(TIME_MS);
        root.t=Number(target);
        root.s[0]={a,0,0,0};root.s[1]={b,1,0,0};root.ns=2;
        fallback(target);
#ifdef TRIAL
        beam(atoi(getenv("WIDTH")),atof(getenv("NOISE")),atof(getenv("BIAS")));
#else
        int w=56;
        for(int attempt=0;attempt<5;attempt++) {
            double start=elapsed();
            double bias[]={1.6,0.8,2.3,1.3,0.0};
            double noise[]={0,1,0.3,1.5,0};
            beam(w,noise[attempt],bias[attempt]);
            double end=elapsed(), remaining=TIME_MS*.001-end;
            if(timeout()||best.size()<=4)break;
            double mult=min(5.,0.75*remaining/max(.0001,end-start));
            if(mult<0.24)break;
            w=min(7500,max(30,int(w*mult)));
        }
#endif
#ifdef LOCAL
        cerr<<"visited "<<visited<<" in "<<elapsed()<<"\n";
#endif
        cout<<best.size()<<'\n';
        for(Op op:best)cout<<op.i<<' '<<op.c<<' '<<op.j<<'\n';
    }
};
Solver solver;
}
int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    u32 a,b; string t;
    if(cin>>a>>b>>t) solver.solve(a,b,t);
}
