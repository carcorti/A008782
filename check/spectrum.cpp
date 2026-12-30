// Independent finite check for A008782, n=16..36. No production code or ABI.
// stdin: n, claimed minimum E, then one low seed. stdout: raw score and order.
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <vector>
using namespace std;
using Order=array<int,36>;
static int n, Q, base, high, floorS, bound, goal, missing;
static uint64_t visits;
static Order p;
static bool seen[400000];
static void require(bool b){ if(!b) exit(2); }
static int square(int x){return x*x;}
static int value(const Order& x){
    int s=3*Q;
    for(int i=0;i<n;++i)s+=x[i]*(4*x[(i+1)%n]+2*x[(i+2)%n]);
    return s;
}
static void emit(const Order& x){
    int s=value(x);
    require(s>=floorS && s<=high && s!=high-2 && (high-s)%2==0);
    if(seen[s])return;
    seen[s]=true;
    --missing;
    cout<<s;
    for(int k=0;k<n;++k)cout<<' '<<x[k];
    cout<<'\n';
}
struct Step{int cost,d;};
static vector<Step> options[211];
static int budget[37];
// All roots. Directed edge cost u^2+3v^2-12|jump| can be negative.
// Check exact unrounded prefix inequality. No partial energy or seed filters.
static void dfs(int len,int u,int cost,uint64_t used){
    ++visits;
    if(len==n){
        int e=4*value(p)-base;
        if(e<=bound)emit(p); // a score below floorS immediately fails
        return;
    }
    for(auto step:options[105+u]){
        int next=cost+step.cost;
        if(n*next>budget[len-2])break;
        int label=p[len-3]+step.d;
        if(label<0 || label>=n || (used&(1ULL<<label)))continue;
        p[len]=label;
        dfs(len+1,u+2*step.d,next,used|(1ULL<<label));
        if(goal>=0 && seen[goal])return;
    }
}
static void search(int cap,int wanted){
    goal=wanted;bound=cap;visits=0;
    for(int j=1;j<=n;j++)budget[j]=j*(4*cap-24*(n-gcd(n,3)));
    for(p[0]=0;p[0]<n;++p[0])
    for(p[1]=0;p[1]<n;++p[1])if(p[1]!=p[0])
    for(p[2]=0;p[2]<n;++p[2])if(p[2]!=p[0] && p[2]!=p[1]){
        dfs(3,2*(p[0]+p[1]+p[2])-3*(n-1),0,
            (1ULL<<p[0])|(1ULL<<p[1])|(1ULL<<p[2]));
        if(goal>=0 && seen[goal])return;
    }
    require(goal<0);
}
int main(){
    int e;
    require(bool(cin>>n>>e) && 16<=n && n<=36 && 0<e && e<=7*n);
    Order seed{},a{};
    for(int i=0;i<n;i++){require(bool(cin>>seed[i]));Q+=i*i;}
    a=seed;sort(a.begin(),a.begin()+n);
    for(int i=0;i<n;i++)require(a[i]==i);
    for(int i=0;i<n;i++)a[(i%2==0)?i/2:n-(i+1)/2]=i;
    high=value(a);base=9*n*square(n-1);floorS=(base+e)/4;
    require(4*floorS==base+e && (high-floorS)%2==0);
    missing=(high-floorS)/2;
    for(int u=-105;u<=105;u++){
        auto& v=options[105+u];
        for(int d=1-n;d<n;d++)if(d)v.push_back({square(u)+3*square(u+2*d)-12*abs(d),d});
        sort(v.begin(),v.end(),[](Step x,Step y){return x.cost<y.cost;});
    }
    search(e-8,-1);
    cerr<<"n="<<n<<" excluded_through="<<e-8<<" prefixes="<<visits<<endl;
    Order t=a;
    vector<int> idx;
    for(int i=0;i<n;i++)if(a[i]<7)idx.push_back(i);
    array<int,7> vals{0,1,2,3,4,5,6};
    do{
        for(int i=0;i<7;i++)t[idx[i]]=vals[i];
        emit(t);
    }while(next_permutation(vals.begin(),vals.end()));
    // Include the identity and every pair of transpositions.
    vector<pair<int,int>> swaps{{0,0}};
    for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)swaps.emplace_back(i,j);
    for(int pos=0;pos<n;pos++){
        for(auto [i,j]:swaps){
            swap(seed[i],seed[j]);
            for(auto [k,l]:swaps){
                swap(seed[k],seed[l]);emit(seed);swap(seed[k],seed[l]);
            }
            swap(seed[i],seed[j]);
        }
        iter_swap(seed.begin()+pos,find(seed.begin()+pos,seed.begin()+n,a[pos]));
    }
    for(int s=floorS;s<high-2;s+=2)if(!seen[s]){
        require(4*s-base<=7*n);
        search(4*s-base,s);
    }
    require(!missing && cout.flush());
}
