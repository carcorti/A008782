/* A008782, Carlo Corti. Serial C17 on 64-bit Linux. See the strategy
   dossier for majorization, the unit deficit exclusion and rotation proof.
   A bit indexes (H-S)/2. Multiplicities are immaterial. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <openssl/evp.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <dirent.h>
#include <signal.h>
#include <sys/resource.h>

enum { MAX=36, WORDS=640, DPMAX=17, RANGE=32, BATCH=262144 };
typedef uint64_t U;
typedef struct { U w[WORDS]; } Mask;
static const int known[]={0,1,1,1,1,8,17,55,110,184,272,384,522,681,874,1101,1354};
static void need(bool ok,const char *msg){
    if(!ok){fprintf(stderr,"ERROR %s\n",msg);exit(2);}
}
static double now(void){
    struct timespec t;
    need(!clock_gettime(CLOCK_MONOTONIC,&t),"clock");
    return (double)t.tv_sec+(double)t.tv_nsec*1e-9;
}
static U bit(int i){return UINT64_C(1)<<i;}
static int sq(int i){return (int)((int64_t)i*i);}
static void swap(int *a,int *b){int t=*a;*a=*b;*b=t;}
static int n,m,last;
static int64_t H,base,emax;
static int high[MAX];
static int64_t score(const int *p){
    if(n==1)return 0;
    int64_t s=0;int a=p[n-2],b=p[n-1];
    for(int i=0;i<n;i++){s+=sq(a+b+p[i]);a=b;b=p[i];}
    return s;
}
static int index_of(int64_t s){
    need(s>=0 && H>=s && (H-s)%2==0 && 4*s>=base,"score bounds");
    return (int)((H-s)/2);
}
static void setup(int size){
    need(size>=1 && size<=MAX,"size");
    n=size;m=n-1;base=INT64_C(9)*n*m*m;
    int k=0;
    for(int i=0;i<n;i+=2)high[k++]=i;
    for(int i=m-(m%2==0);i>=1;i-=2)high[k++]=i;
    H=score(high);
    if(n>=5)need(H==INT64_C(9)*(n*m*(2*n-1)/6)-24*n+56,"maximum");
    emax=4*H-base;last=(int)(emax/8);
    need(last>=0 && last<64*WORDS,"mask bound");
}
static void mark(Mask *a,int i){a->w[i/64]|=bit(i%64);}
static bool has(const Mask *a,int i){return (a->w[i/64]&bit(i%64))!=0;}
static int count(const Mask *a){
    int c=0;
    for(int i=0;i<WORDS;i++)c+=__builtin_popcountll(a->w[i]);
    return c;
}
static int charge(int t){int64_t x=t-3*m/2;return (int)(x*(x-1)/2);}
static void shift(U *out,const U *in,int w,int d){
    int k=d/64,b=d%64;
    for(int i=k;i<w;i++){
        out[i]|=in[i-k]<<b;
        if(b && i>k)out[i]|=in[i-k-1]>>(64-b);
    }
}
/* Dense layout: remove the two endpoints from the subset index. */
static int erase(int s,int i){return (s&((1<<i)-1))|((s>>(i+1))<<i);}
static size_t cell(int s,int i,int j,int r){
    int a=i<j?i:j,b=i+j-a;
    return (size_t)(((i*(r-1)+j-(j>i))<<(r-2))+erase(erase(s,b),a));
}
static Mask full(void){
    need(n<=DPMAX,"DP size");
    Mask ans={0};
    if(n<=4){mark(&ans,0);return ans;}
    int r=n-2,all=(1<<r)-1,c=3*m/2;
    int top=(int)((H-(INT64_C(2)*c+1)*3*(n*m/2)+n*c*(c+1))/2),w=top/64+1;
    size_t cells=(size_t)(r*(r-1)<<(r-2));
    need(w>=1 && w<=26 && cells<=1720320,"DP capacity");
    for(int b=1;b<n;b++){
        int v[MAX];
        for(int i=0;i<r;i++)v[i]=i+1+(i+1>=b);
        U *p=calloc(cells*(size_t)w,sizeof(U));
        need(p!=NULL,"DP allocation");
        for(int s=1;s<=all;s++){
            for(int I=s;I;I&=I-1){
                int i=__builtin_ctz((unsigned)I);
                for(int J=s^(1<<i);J;J&=J-1){
                    int j=__builtin_ctz((unsigned)J);
                    U *row=p+cell(s,i,j,r)*(size_t)w;
                    if(s==((1<<i)|(1<<j))){
                        int t=charge(b+v[i])+charge(b+v[i]+v[j]);
                        need(t<=top,"DP init");row[t/64]|=bit(t%64);
                    }
                    if(s==all){
                        int end=charge(v[i]+v[j])+charge(v[j]+b);
                        for(int h=0;h<w;h++)for(U z=row[h];z;z&=z-1){
                            int t=64*h+__builtin_ctzll(z)+end;
                            need(t<=top,"DP closure");mark(&ans,top-t);
                        }
                    }
                    for(int K=all^s;K;K&=K-1){
                        int k=__builtin_ctz((unsigned)K);
                        shift(p+cell(s|(1<<k),j,k,r)*(size_t)w,row,w,charge(v[i]+v[j]+v[k]));
                    }
                }
            }
        }
        free(p);
    }
    return ans;
}

typedef struct {int d,r;} Move;
static Move moves[2*RANGE+1][2*MAX];
typedef struct {int u,q,r,next;} Frame;
typedef struct {
    unsigned char id[32],parent[32];
    U nodes,seen,first_nodes;
    int schema,size,cap,depth,root,seeds,passes,first_cap,mode,answer;
    int p[MAX],seed[MAX],oldseed[MAX];
    Frame f[MAX+1];
    Mask low,witness,prior,result;
    unsigned char checksum[32];
} Record;
_Static_assert(sizeof(Record)<128000,"receipt limit");
static Record a;
static int B;
static void tables(void){
    B=a.cap-4*n+6*(n%3==0?3:1);
    for(int u=-RANGE;u<=RANGE;u++){
        Move *t=moves[u+RANGE];
        int k=0;
        for(int d=-m;d<=m;d++)if(d){
            Move x={d,(abs(d)-1)*(abs(d)-2)+sq(u+d)};
            int j=k++;
            while(j && t[j-1].r>x.r){t[j]=t[j-1];j--;}
            t[j]=x;
        }
        t[k]=(Move){0,1000000};
    }
}
static void begin(int cap){
    need(cap>=6*n && cap<=7*n,"pass cap");
    a.cap=cap;a.root=0;a.depth=0;a.seen=0;a.seeds=0;
    memset(&a.low,0,sizeof a.low);tables();
}
static void accept(void){
    int64_t s=score(a.p);
    if(4*s-base>a.cap)return;
    mark(&a.low,index_of(s));
    if(!a.seeds){memcpy(a.seed,a.p,sizeof a.p);a.seeds=1;}
}
/* A suspended frame points at the next unexamined move. Completed leaves
   are rescored directly, so no closing-edge pruning assumption is needed. */
static bool traverse(U limit,bool pair){
    int *p=a.p;
    while(a.nodes<limit){
        int k=a.depth;
        if(!k){
            if(a.root==n*n*n)return true;
            int x=a.root++;
            int i=x/n/n,j=x/n%n,l=x%n;
            if(i==j || j==l || i==l || (pair && i>j))continue;
            int u=2*(i+j+l)-3*m;
            if(abs(u)>5 || sq(u)>a.cap)continue;
            p[0]=i;p[1]=j;p[2]=l;
            a.f[3]=(Frame){u,sq(u),0,0};
            a.depth=3;a.seen=bit(i)|bit(j)|bit(l);a.nodes++;
            continue;
        }
        Frame *f=&a.f[k];
        int left=(int)((int64_t)B*(k-2)/n)-f->r;
        Move *t=moves[RANGE+f->u];
        bool down=false;
        while(t[f->next].r<=left){
            Move v=t[f->next++];
            int x=p[k-3]+v.d;
            if(x<0 || x>=n || (a.seen&bit(x)))continue;
            int u=f->u+2*v.d,q=f->q+sq(u);
            if(q>a.cap)continue;
            p[k]=x;a.nodes++;
            if(k+1==n){accept();down=true;break;}
            a.f[k+1]=(Frame){u,q,f->r+v.r,0};
            a.depth=k+1;a.seen|=bit(x);down=true;break;
        }
        if(!down){
            if(k==3){a.depth=0;a.seen=0;}
            else {a.depth--;a.seen^=bit(p[k-1]);}
        }
    }
    return false;
}
static void emit(const int *p){
    int i=index_of(score(p));
    need(i!=1,"unit deficit witness");
    mark(&a.witness,i);
}
static void top_orders(int *p,int k){
    if(k==7){emit(p);return;}
    for(int j=k;j<7;j++){
        swap(&p[j],&p[k]);top_orders(p,k+1);swap(&p[j],&p[k]);
    }
}
static int missing(void){
    for(int i=0;i<=last && emax-8*i>a.cap;i++)
        if(i!=1 && !has(&a.witness,i))return (int)(emax-8*i);
    return 0;
}
static void bridge(int variant){
    int p[MAX];
    for(int i=0;i<n;i++)p[i]=variant==1?m-a.seed[i]:a.seed[i];
    for(int step=0;step<n;step++){
        emit(p);
        for(int i=0;i<n;i++)for(int j=0;j<i;j++){
            swap(p+i,p+j);emit(p);
            for(int b=0;b<n;b++)for(int c=0;c<b;c++){
                swap(p+b,p+c);emit(p);swap(p+b,p+c);
            }
            swap(p+i,p+j);
        }
        int k=variant==2?m-step:step,j=k;
        while(p[j]!=high[k])j=(j+1)%n;
        swap(p+j,p+k);
    }
    emit(p);a.passes++;
}
static void cover(void){
    int p[MAX];
    /* Rotate the maximum so the seven smallest labels occupy slots 0..6. */
    for(int i=0;i<n;i++)p[i]=high[(n-3+i)%n];
    top_orders(p,0);
    if(a.seeds)for(int i=0;i<3 && missing();i++)bridge(i);
    for(int i=0;i<=last;i++){
        int64_t e=emax-8*i;
        if(e<=a.cap && has(&a.witness,i))need(has(&a.low,i),"lost low witness");
        if(a.first_cap && e<=a.first_cap)need(has(&a.low,i)==has(&a.prior,i),"pass disagreement");
    }
}
static volatile sig_atomic_t stopped;
static void stop(int sig){(void)sig;stopped=1;}
static double deadline,last_save;
static void save_state(void);
/* Diagnostic only, never a receipt. Bit i uses E = emax - 8*i.
   Preserve both sides of an unresolved seam in the operator log. */
static void uncovered(void){
    fprintf(stderr,"UNCOVERED n=%d cap=%d emax=%"PRId64" nodes=%"PRIu64"\n",
            n,a.cap,emax,a.nodes);
    for(int w=0;w<=last/64;w++)
        fprintf(stderr,"word=%d low=%016"PRIx64" witness=%016"PRIx64"\n",
                w,a.low.w[w],a.witness.w[w]);
    need(!fflush(stderr) && !ferror(stderr),"gap log");
    need(false,"uncovered spectrum");
}
static bool solve(void){
    if(n<=15){a.result=full();a.mode=1;}
    else {
        if(!a.cap)begin(6*n);
        else tables();
        for(;;){
            need(a.nodes<=UINT64_MAX-BATCH,"work overflow");
            if(stopped || now()>=deadline)return false;
            if(!traverse(a.nodes+BATCH,true)){
                double t=now();
                if(stopped || t>=deadline)return false;
                if(t-last_save>=40){
                    save_state();last_save=t;
                    fprintf(stderr,"n=%d cap=%d nodes=%"PRIu64" root=%d\n",n,a.cap,a.nodes,a.root);
                }
                continue;
            }
            cover();
            int gap=missing();
            if(!gap){
                a.result=a.low;
                for(int i=0;i<WORDS;i++)a.result.w[i]|=a.witness.w[i];
                a.mode=2;break;
            }
            fprintf(stderr,"n=%d C=%d max_gap=%d seed=%d\n",n,a.cap,gap,a.seeds);
            if(!a.first_cap && (!a.seeds || gap<=7*n)){
                a.first_cap=a.cap;a.first_nodes=a.nodes;a.prior=a.low;
                memcpy(a.oldseed,a.seed,sizeof a.seed);
                begin(a.seeds?gap:7*n);continue;
            }
            if(n>DPMAX)uncovered();
            a.result=full();a.mode=3;
            for(int i=0;i<=last;i++){
                if(emax-8*i<=a.cap)need(has(&a.low,i)==has(&a.result,i),"fallback disagreement");
                if(has(&a.witness,i))need(has(&a.result,i),"fallback witness");
            }
            break;
        }
    }
    a.answer=count(&a.result);
    need(has(&a.result,0) && (n<16 || !has(&a.result,1)),"top");
    if(n<=16)need(known[n]==a.answer,"known count");
    return true;
}
static void init(int size){
    setup(size);memset(&a,0,sizeof a);a.size=n;a.schema=1;
}
static void compare_low(const Mask *ref,int cap){
    init(n);begin(cap);
    need(traverse(UINT64_MAX,false),"unpaired");
    Mask unpaired=a.low;
    U nodes=a.nodes;
    init(n);begin(cap);
    while(!traverse(a.nodes+17,true)){}
    need(!memcmp(&unpaired,&a.low,sizeof a.low) && nodes==2*a.nodes,"complement");
    for(int i=0;i<=last;i++)
        need(has(&a.low,i)==(emax-8*i<=cap && has(ref,i)),"exhaustive low");
    fprintf(stderr,"n=%d cap=%d paired=%"PRIu64" unpaired=%"PRIu64"\n",n,cap,a.nodes,nodes);
}
static void check(void){
    for(int k=1;k<=16;k++){
        init(k);need(solve(),"interrupted check");
        Mask ref=k<16?a.result:full();
        if(k==16)need(!memcmp(&ref,&a.result,sizeof ref),"raw support");
        printf("n=%d count=%d mode=%d PASS\n",n,a.answer,a.mode);
        if(k>=7){compare_low(&ref,6*k);compare_low(&ref,7*k);}
    }
}
static int number(const char *s,int max){
    need(*s && strspn(s,"0123456789")==strlen(s),"decimal required");
    errno=0;long v=strtol(s,NULL,10);
    need(!errno && v>=1 && v<=max,"out of range");return (int)v;
}
static int dir=-1;
/* Private directory, cooperative single writer, native ABI. Integrity
   detects accidents, not deliberate rewriting by the directory owner. */
static unsigned char id[32],parent[32];
static void identity(void){
    FILE *fp=fopen("/proc/self/exe","rb");
    EVP_MD_CTX *ctx=EVP_MD_CTX_new();
    need(fp && ctx && EVP_DigestInit_ex(ctx,EVP_sha256(),NULL)==1,"identity");
    unsigned char buf[8192];
    size_t r;
    while((r=fread(buf,1,sizeof buf,fp)))
        need(EVP_DigestUpdate(ctx,buf,r)==1,"digest");
    need(!ferror(fp) && !fclose(fp) && EVP_DigestFinal_ex(ctx,id,NULL)==1,"build");
    EVP_MD_CTX_free(ctx);
}
static void digest(unsigned char *out){
    need(EVP_Digest(&a,offsetof(Record,checksum),out,NULL,EVP_sha256(),NULL)==1,"SHA256");
}
static void sync_dir(void){need(!fsync(dir),"sync directory");}
static void save_state(void){
    if(dir<0)return;
    digest(a.checksum);
    int fd=openat(dir,"next.tmp",O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW,0600);
    need(fd>=0,"create temporary");
    need(write(fd,&a,sizeof a)==(ssize_t)sizeof a && !fsync(fd) && !close(fd),"write state");
    need(!renameat(dir,"next.tmp",dir,"state.dat"),"save state");
    sync_dir();
}
static void permutation(const int *p){
    U used=0;
    for(int j=0;j<n;j++){
        int x=p[j];
        need(x>=0 && x<n && !(used&bit(x)),"seed");used|=bit(x);
    }
}
static void validate(void){
    need(a.schema==1 && a.mode>=0 && a.mode<=3 && a.passes>=0 && a.passes<=6,"phase");
    if(n<=15)need(a.mode==1 && !a.cap,"small phase");
    else {
        need((a.mode==0 || a.mode==2 || (a.mode==3 && n<=17)) &&
             a.cap>=6*n && a.cap<=7*n && a.first_cap==(a.cap==6*n?0:6*n)
             && a.first_nodes<=a.nodes && a.root>=0 && a.root<=n*n*n,"pass");
        need(a.seeds==0 || a.seeds==1,"seed flag");
        if(a.seeds){
            permutation(a.seed);
            need(has(&a.low,index_of(score(a.seed))),"seed score");
        }else need(!count(&a.low),"seed missing");
        if(count(&a.prior)){
            permutation(a.oldseed);
            need(has(&a.prior,index_of(score(a.oldseed))),"prior seed");
        }
        tables();
        U used=0;
        int q=0,r=0;
        need(!a.depth || (a.depth>=3 && a.depth<n),"depth");
        for(int k=0;k<a.depth;k++){
            int x=a.p[k];
            need(x>=0 && x<n && !(used&bit(x)),"path");used|=bit(x);
            if(k<2)continue;
            int u=2*(x+a.p[k-1]+a.p[k-2])-3*m;
            Frame f=a.f[k+1];q+=sq(u);
            if(k==2)need(abs(u)<=5 && a.p[0]<a.p[1] &&
                (a.p[0]*n+a.p[1])*n+x+1==a.root,"root");
            else {
                Frame prev=a.f[k];
                need(prev.next>0 && abs(prev.u)<=RANGE,"cursor");
                Move v=moves[prev.u+RANGE][prev.next-1];
                need(a.p[k-3]+v.d==x,"edge");r+=v.r;
            }
            need(f.u==u && q==f.q && q<=a.cap && r==f.r && r*n<=B*(k-2)
                 && f.next>=0 && f.next<=2*m,"frame");
        }
        need(used==a.seen,"used set");
        if(a.mode)need(!a.depth && a.root==n*n*n,"unfinished tree");
    }
    for(int i=0;i<WORDS*64;i++){
        bool lo=has(&a.low,i),prior=has(&a.prior,i),w=has(&a.witness,i),z=has(&a.result,i);
        int64_t e=emax-8*i;
        if(i>last)need(!lo && !prior && !w && !z,"padding");
        if(lo)need(e<=a.cap,"low range");
        if(prior)need(a.first_cap && e<=a.first_cap,"prior range");
        if(n>=16 && i==1)need(!lo && !prior && !w && !z,"unit deficit");
        if(!a.mode)need(!z,"premature result");
        if(a.mode>=2){
            if(e<=a.first_cap && a.first_cap)need(prior==lo,"overlap");
            if(e<=a.cap)need(lo==z,"low coverage");
            if(w)need(z,"witness inclusion");
            if(a.mode==2 && e>a.cap && i!=1)need(w && z,"gap");
        }
    }
    need(count(&a.result)==a.answer,"cardinality");
    if(a.mode)need(has(&a.result,0) && (n>16 || a.answer==known[n]),"receipt");
}
static void restore(const char *file){
    int fd=openat(dir,file,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    struct stat s;
    need(fd>=0 && !fstat(fd,&s) && S_ISREG(s.st_mode) && s.st_size==(off_t)sizeof a
        && read(fd,&a,sizeof a)==(ssize_t)sizeof a && !close(fd),"read record");
    unsigned char hash[32];digest(hash);
    need(!memcmp(hash,a.checksum,32) && !memcmp(id,a.id,32) &&
         !memcmp(parent,a.parent,32) && a.size==n,"checksum, build or chain");
    validate();
}
static void filename(char *s,int k){
    need(snprintf(s,16,"%03d.dat",k)==7,"filename");
}
static int scan(const char *path,bool *state){
    dir=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);
    need(dir>=0 && !flock(dir,LOCK_EX|LOCK_NB),"directory or lock");
    DIR *d=fdopendir(dup(dir));need(d!=NULL,"scan");
    bool tmp=false;
    int end=0,num=0;
    for(;;){
        errno=0;
        struct dirent *entry=readdir(d);
        if(!entry){need(!errno,"directory read");break;}
        const char *s=entry->d_name;
        if(!strcmp(s,".") || !strcmp(s,".."))continue;
        struct stat st;
        need(!fstatat(dir,s,&st,AT_SYMLINK_NOFOLLOW) && S_ISREG(st.st_mode)
            && st.st_nlink==1 && st.st_uid==geteuid(),"unexpected object");
        if(!strcmp(s,"next.tmp")){tmp=true;continue;}
        if(!strcmp(s,"state.dat")){*state=true;continue;}
        char file[16];int k=1;
        for(;k<=MAX;k++){filename(file,k);if(!strcmp(s,file))break;}
        need(k<=MAX,"unexpected file");
        if(k>end)end=k;
        num++;
    }
    need(!closedir(d) && num==end && (!*state || end<MAX),"broken prefix");
    for(int k=1;k<=end;k++){
        char file[16];filename(file,k);setup(k);restore(file);
        need(a.mode!=0,"partial receipt");memcpy(parent,a.checksum,32);
    }
    if(*state){setup(end+1);restore("state.dat");}
    if(tmp){
        need(*state || end>0,"inspect orphan temporary in new directory");
        need(!unlinkat(dir,"next.tmp",0),"discard interrupted temporary");sync_dir();
    }
    return end;
}
static void report(const char *status,double start,U before){
    struct rusage ru;
    need(!getrusage(RUSAGE_SELF,&ru),"usage");
    double t=now();
    fprintf(stderr,"%s n=%d mode=%d cap=%d nodes=%"PRIu64" root=%d seconds=%.3f rate=%.0f rss_KiB=%ld remaining=%.1f\n",
            status,n,a.mode,a.cap,a.nodes,a.root,t-start,(double)(a.nodes-before)/(t-start+1e-9),
            ru.ru_maxrss,deadline>t?deadline-t:0.);
}
static int execute(int target,const char *path){
    identity();bool state=false;
    int end=scan(path,&state);
    need(target>=end+(int)state,"target behind durable work");
    for(int k=end+1;k<=target;k++){
        if(stopped || now()>=deadline){fprintf(stderr,"PAUSED prefix=%d\n",k-1);return 75;}
        if(!state){init(k);memcpy(a.parent,parent,32);memcpy(a.id,id,32);}
        double start=last_save=now();U before=a.nodes;
        if(!a.mode){
            if(!solve()){validate();save_state();report("PAUSED",start,before);return 75;}
            validate();save_state();restore("state.dat");
        }
        char file[16];filename(file,k);
        need(!renameat(dir,"state.dat",dir,file),"commit");
        sync_dir();memcpy(parent,a.checksum,32);state=false;
        report("COMMITTED",start,before);
    }
    for(int k=1;k<=target;k++){
        if(k==1)memset(parent,0,sizeof parent);
        char file[16];filename(file,k);setup(k);restore(file);
        memcpy(parent,a.checksum,32);
        need(printf("%d %d\n",k,a.answer)>0,"output");
    }
    need(!fflush(stdout) && !close(dir),"finish");return 0;
}
int main(int argc,char **argv){
    deadline=now()+300;
    struct sigaction sa={0};
    sa.sa_handler=stop;
    sa.sa_flags=SA_RESTART;
    need(!sigemptyset(&sa.sa_mask) && !sigaction(SIGTERM,&sa,NULL)
         && !sigaction(SIGINT,&sa,NULL),"signals");
    if(argc==2 && !strcmp(argv[1],"check")){check();return 0;}
    if(argc==5 && !strcmp(argv[1],"run")){
        deadline=now()+number(argv[4],3000);
        return execute(number(argv[2],MAX),argv[3]);
    }
    need(argc==3 || argc==5,"check | probe N | ref N | bench N CAP NODES | run N DIR SECONDS");
    init(number(argv[2],MAX));
    if(argc==5 && !strcmp(argv[1],"bench")){
        need(n>=16,"bench size");begin(number(argv[3],7*n));
        double t=now();
        bool done=traverse((U)number(argv[4],50000000),true);
        report(done?"TREE":"SAMPLE",t,0);return 0;
    }
    need(argc==3,"arguments");
    if(!strcmp(argv[1],"ref"))a.result=full();
    else {
        double t=now();
        need(!strcmp(argv[1],"probe") && solve(),"probe");
        validate();report("PROBE",t,0);
    }
    for(int i=0;i<=last;i++)if(has(&a.result,i))printf("%"PRId64"\n",H-2*i);
    need(!fflush(stdout),"output");return 0;
}
