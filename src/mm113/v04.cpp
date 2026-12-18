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
    u32 w[12] = {};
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
    Number reduce(int r, u32 d, u32 scale=1) const {
        Number a = *this;
        if(scale!=1) {
            u64 t=scale-1;
            for(int i=0;i<n;i++) {
                t+=u64(w[i])*scale;
                a.w[i]=u32(t); t>>=32;
            }
            if(t) a.w[a.n++]=u32(t);
        }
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
        if(sign=='/')t=t.reduce(0,d.v,a.v);
        else t=t.reduce(sign=='-'?-int(a.v):int(a.v), d.v);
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
        assert(size==n);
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
    Item aux={};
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
    Beam q[6];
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
    const State* current=nullptr;
    u64 low;
    double curT=0, jitter=0, bonus=0;
    double weights[MAXS+1];
    u64 curHash=0;
    void push(int cost, Item d, Item a, char sign,u32 adjustment=0,Item aux={}){
        if(aux.op && aux.v==d.v)return;
        int h=curDepth+cost;
        if(h>=(int)best.size()||h>=MAXOPS)return;
        auto &b=q[h%6];
        double score=sign=='/'?(curT*a.v+adjustment)/d.v:
                            (curT-(sign=='-'?-double(a.v):double(a.v)))/d.v;
        if(score<=CAP && score>=1) {
            int pos=p.find(u32(score+0.5));
            if(pos>=0 && h+int(pos>=curSize)<(int)best.size()){
                State s=*current;
                if(aux.op)s.append(aux);
                s.push(d,a,sign);
                if(s.t.n==1 && s.t.w[0]==p.data[pos].v)answer(s,p.data[pos]);
                return;
            }
        }
        double metric=score*weights[curSize+bool(d.op)+bool(a.op)+bool(aux.op)];
        if(score<=0 || metric>=b.cutoff)return;
        if(jitter>0)metric*=1+jitter*random01();
        if(metric>=b.cutoff)return;
        u64 key;
        memcpy(&key,&score,8);
        int shift=__builtin_ctz(d.v);
        u32 odd=d.v>>shift, x=(3*odd)^2;
        x*=2-odd*x; x*=2-odd*x; x*=2-odd*x;
        u64 numerator=sign=='/'?low*a.v+adjustment:low-(sign=='-'?-int(a.v):int(a.v));
        u32 fingerprint=u32(numerator>>shift)*x;
        key=(key>>4)^u64(fingerprint)*0x7f4a7c15u;
        b.insert({metric,key,curIdx,d,a,sign,aux});
    }
    // Find an offset that takes two new arithmetic instructions to produce.
    void deepOffset(Item d,u32 r,char sign){
        int depth=4+bool(d.op);
        if(!r || (sign=='+' && r>=curT) || p.find(r)>=0)return;
        const unsigned char k=curSize;
        for(unsigned char i=0;i<k;i++){
            u32 a=p.data[i].v;
            int ix;
            if(r>a) {
                ix=p.find(r-a);
                if(ix>=k)push(depth,d,{r,k,i,'+'},sign,0,p.data[ix]);
            } else {
                ix=p.find(a-r);
                if(ix>=k)push(depth,d,{r,i,k,'-'},sign,0,p.data[ix]);
            }
            ix=p.find(a+r);
            if(ix>=k)push(depth,d,{r,k,i,'-'},sign,0,p.data[ix]);
            if(a>1 && r%a==0) {
                ix=p.find(r/a);
                if(ix>=k)push(depth,d,{r,k,i,'*'},sign,0,p.data[ix]);
            }
        }
    }
    // Try multipliers that require two new instructions.
    void bigFactors(const State &st,double cut3,double cut4) {
        unsigned char n=curSize;
        if(n>12)return;
        u32 least=u32(min(1e9,max(cut3,1000.)));
        u32 least4=u32(min(1e9,max(cut4,2000.)));
        for(int i=n;i<p.size;i++){
            Item aux=p.data[i];
            u32 x=aux.v;
            for(unsigned char j=0;j<n;j++){
                u32 y=p.data[j].v;
                auto test=[&](Item d) {
                    u32 v=d.v;
                    if(v<least || v>CAP || p.find(v)>=0)return;
                    u32 r=st.t.mod(v);
                    if(!r)push(3,d,{},0,0,aux);
                    if(v<least4)return;
                    int ix=p.find(r);
                    if(ix>=0 && r<curT){
                        if(ix==i)push(4,d,{x,n,0,0},'+',0,aux);
                        else push(4+(ix>=n),d,p.data[ix],'+',0,aux);
                    }
                    ix=p.find(v-r);
                    if(ix>=0){
                        if(ix==i)push(4,d,{x,n,0,0},'-',0,aux);
                        else push(4+(ix>=n),d,p.data[ix],'-',0,aux);
                    }
                };
                if(aux.op=='*' || aux.op=='/' || j>=max(aux.a,aux.b)){
                    test({x+y,n,j,'+'});
                    if(x>y)test({x-y,n,j,'-'});
                    if(x<y)test({y-x,j,n,'-'});
                }
                if(aux.op!='*' && u64(x)*y<=CAP)test({x*y,n,j,'*'});
            }
        }
    }
    void expand(const State& st) {
        ++visited;
        p.build(st);
        int n=st.ns;
        curT=st.t.approx();
        if(direct(st,curDepth)<=2 || int(best.size())<=curDepth+2)return;
        curHash=st.t.w[0];
        current=&st;
        low=(u64(st.t.w[1])<<32)|st.t.w[0];
        curSize=n;
        if(st.ns<6) {
            auto &b=q[(curDepth+1)%6];
            for(int i=n;i<p.size;i++){
                Item a=p.data[i];
                double qv=curT*(1.0+random01())*weights[n+1];
                if(qv<b.cutoff)
                    b.insert({qv,curHash+u64(a.v)*0xf00d123ull+st.s[n-1].v,curIdx,{},a,0});
            }
        }
        double threshold[6];
        for(int k=1;k<=5;k++)threshold[k]=max(0.,(curT-CAP)*weights[min(MAXS,n+min(k-1,3))]/q[(curDepth+k)%6].cutoff);
        bigFactors(st,threshold[3],threshold[4]);
        for(int i=0;i<p.size;i++){
            Item d=p.data[i];
            u32 v=d.v;
            bool nd=i>=n;
            if(v<2 || v<threshold[1+nd])continue;
            u32 r=st.t.mod(v);
            if(!r)push(1+nd,d,{},0);
            if(v<threshold[2+nd])continue;
            u32 neg=v-r;
            if(!nd && v>=max(2000.,threshold[4]) && n+2<=MAXS){
                deepOffset(d,r,'+');
                deepOffset(d,neg,'-');
            }
            if(nd && v>=max(50000.,threshold[5]) && n<=16){
                deepOffset(d,r,'+');
                deepOffset(d,neg,'-');
            }
            double lim=v/max(3.,threshold[2+nd]);
            for(int j=0;j<n;j++) {
                u32 a=p.data[j].v;
                u32 rem=a%v;
                if(rem==r && a<curT)push(2+nd+(j>=n),d,p.data[j],'+');
                if(rem==neg)push(2+nd+(j>=n),d,p.data[j],'-');
                if(a>1 && a<=lim){
                    u32 delta=u64(neg)*a%v;
                    if(delta<a)push(2+nd,d,p.data[j],'/',delta);
                }
            }
            if(v<threshold[3+nd] || (nd && v<1500) || (v<16 && n>=7))continue;
            if(!nd && (v<10000 || n<7)) {
                for(int j=n;j<p.size;j++) {
                    u32 a=p.data[j].v;
                    u32 rem=a%v;
                    if(rem==r && a<curT)push(3,d,p.data[j],'+');
                    if(rem==neg)push(3,d,p.data[j],'-');
                    if(a>1 && a<=lim){
                        u32 delta=u64(neg)*a%v;
                        if(delta<a)push(3,d,p.data[j],'/',delta);
                    }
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
    struct Start {
        Item pool[8];
        int n;
        Item d,a;
        char sign;
        double ratio;
        u64 key;
    };
    vector<Start> startAt[10];
    struct Reminder {u32 v,r;};
    Reminder rems[1<<16]={};
    u32 initMod(u32 d) {
        auto &rr=rems[(d*0x9e3779b9u)>>16];
        if(rr.v!=d){rr.v=d;rr.r=root.t.mod(d);}
        return rr.r;
    }
    State prep;
    int prefixes=0;
    void record(int i,int j,char sign) {
        int n=prep.ns;
        u32 d=prep.s[i].v,a=sign?prep.s[j].v:0;
        int depth=n-1+(sign!=0);
        double ratio=d/double(sign=='/'?a:1);
        if (ratio<1<<(2*n-2))return;
        u64 id=u64(d)*0x9e3779b97f4a7c15ull+u64(a)*0x45d9f3bu+sign;
        Start s;
        s.n=n;s.d={d,(unsigned char)i,0,0};s.a={a,(unsigned char)j,0,0};s.sign=sign;
        s.key=id;s.ratio=ratio;
        copy(prep.s+2,prep.s+n,s.pool+2);
        startAt[depth].push_back(s);
    }
    void startMatch(int i,int j,u32 r) {
        u32 d=prep.s[i].v, a=prep.s[j].v;
        u32 x=a%d;
        if(x==r && a<curT)record(i,j,'+');
        if(x==d-r)record(i,j,'-');
        if(a>1 && d/a>=32 && u64(d-r)*a%d<a)record(i,j,'/');
    }
    void prepPairs(int mask){
        p.build(prep);
        int n=prep.ns;
        int covers[128];
        for(int i=n;i<p.size;i++)
            covers[i]=(1<<p.data[i].a)|(1<<p.data[i].b);
        prep.ns=n+2;
        for(int i=n;i<p.size;i++){
            u32 d=p.data[i].v;
            if(d<16384)continue;
            u32 r=initMod(d);
            int need=mask&~covers[i];
            prep.s[n]=p.data[i];
            for(int j=n;j<p.size;j++){
                if((covers[j]&need)!=need || i==j)continue;
                u32 a=p.data[j].v;
                u32 x=a%d;
                if(x==r && a<curT){
                    prep.s[n+1]=p.data[j];record(n,n+1,'+');
                }
                if(x==d-r){
                    prep.s[n+1]=p.data[j];record(n,n+1,'-');
                }
                if(a>1 && a<=d/16384 && u64(d-r)*a%d<a){
                    prep.s[n+1]=p.data[j];record(n,n+1,'/');
                }
            }
        }
        prep.ns=n;
    }
    void startDfs(int start,int mask,int levels) {
        int n=prep.ns;
        if(n==6)prepPairs(mask);
        if(n>=5 && (mask&(mask-1))==0) {
            u32 d=prep.s[n-1].v;
            if(d>=128 && initMod(d)==0)record(n-1,0,0);
        }
        if(n>=5 && __builtin_popcount((unsigned)mask)<=2){
            int unused=mask&~(1<<(n-1));
            u32 d=prep.s[n-1].v;
            u32 r=d>=128?initMod(d):0;
            for(int j=0;j<n-1;j++){
                if(unused && unused!=(1<<j))continue;
                if(d>=128)startMatch(n-1,j,r);
                u32 a=prep.s[j].v;
                if(a>=128)startMatch(j,n-1,initMod(a));
            }
        }
        if(levels==0)return;
        if((++prefixes&255)==0 && timeout())return;
        u32 tried[130];int count=0;
        for(int i=start;i<n;i++)for(int j=i;j>=0;j--){
            int next=(mask&~((1<<i)|(1<<j)))|(1<<n);
            if(__builtin_popcount((unsigned)next)>levels+1)continue;
            unsigned char l=i,k=j;
            u32 x=prep.s[i].v,y=prep.s[j].v;
            if(x<y){swap(l,k);swap(x,y);}
            auto go=[&](u32 z,char op){
                if(!z || z>CAP || (n>2 && i==start && z<prep.s[n-1].v))return;
                for(int b=0;b<n;b++)if(prep.s[b].v==z)return;
                for(int b=0;b<count;b++)if(tried[b]==z)return;
                tried[count++]=z;
                prep.s[n]={z,l,k,op};
                ++prep.ns;
                startDfs(i,next,levels-1);
                --prep.ns;
            };
            go(x+y,'+');go(x-y,'-');
            if(u64(x)*y<=CAP)go(x*y,'*');
            go(x/y,'/');
        }
    }
    void initStart(int depth) {
        prep=root;
        curT=root.t.approx();
        startDfs(0,0,depth);
        for(auto &v:startAt){
            sort(v.begin(),v.end(),[](const Start &a,const Start &b){
                return a.ratio!=b.ratio?a.ratio>b.ratio:a.key<b.key;
            });
            v.erase(unique(v.begin(),v.end(),[](const Start &a,const Start &b){return a.key==b.key;}),v.end());
#ifdef LOCAL
            if(v.size())cerr<<"prefixes "<<v.size()<<" \t"<<log2(v.front().ratio)<<" \t"<<log2(v.back().ratio)<<"\n";
#endif
        }
#ifdef LOCAL
        cerr<<"init "<<elapsed()<<"\n";
#endif
    }
    void beam(int width,double noise,double bias=0) {
        long long prev=visited;
        vector<State> layers[6];
        for(auto &b:q)b.reset(width);
        layers[0].push_back(root);
        jitter=noise;
        bonus=bias;
        for(int i=0;i<=MAXS;i++)weights[i]=exp2(-i*bonus);
        for(curDepth=0; curDepth<min(MAXOPS,(int)best.size());curDepth++){
            int slot=curDepth%6;
            auto &b=q[slot];
            auto &v=layers[slot];
            if(curDepth) {
                if(curDepth<10){
                    auto &starts=startAt[curDepth];
                    for(int i=0;i<(int)starts.size();i++){
                        auto &z=starts[i];
                        double rank=root.t.approx()/z.ratio*weights[z.n];
                        if(rank>b.cutoff)break;
                        b.insert({rank*(1+jitter*random01()),z.key,-i-1,z.d,z.a,z.sign});
                    }
                }
                b.trim(); v.clear();
                for(auto &c:b.v){
                    int cost=1+bool(c.d.op)+bool(c.a.op)+bool(c.sign)+bool(c.aux.op);
                    if(!c.d.v)cost=1;
                    if(c.parent<0){
                        auto &z=startAt[curDepth][-c.parent-1];
                        v.push_back(root);
                        v.back().ns=z.n;
                        copy(z.pool+2,z.pool+z.n,v.back().s+2);
                    } else v.push_back(layers[(curDepth+6-cost)%6][c.parent]);
                    State &s=v.back();
                    if(c.aux.op)s.append(c.aux);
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
        initStart(5);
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
