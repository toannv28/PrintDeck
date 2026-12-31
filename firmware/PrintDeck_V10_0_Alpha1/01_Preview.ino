// V6 original bounded ZIP/PNG codec. No third-party UI or code copied.
class PreviewCodec {
public:
  static const int W=180,H=132;
  static uint16_t le16(const uint8_t* p){return p[0]|(uint16_t)p[1]<<8;}
  static uint32_t le32(const uint8_t* p){return le16(p)|(uint32_t)le16(p+2)<<16;}
  static uint32_t be32(const uint8_t* p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
  static uint32_t crc(const uint8_t* p,size_t n){
    uint32_t c=~0u; while(n--){c^=*p++;for(int j=0;j<8;j++)c=(c>>1)^(0xedb88320u & (0u-(c&1)));}return ~c;
  }
  struct Bits {
    const uint8_t* p;size_t n,pos=0;unsigned bit=0;bool ok=true;
    Bits(const uint8_t* a,size_t b):p(a),n(b){}
    unsigned get(unsigned k){unsigned v=0;for(unsigned i=0;i<k;i++){if(pos>=n){ok=false;return 0;}v|=((p[pos]>>bit)&1u)<<i;if(++bit==8){bit=0;++pos;}}return v;}
    void align(){if(bit){bit=0;++pos;}}
  };
  struct Huff {
    uint16_t count[16]={},symbol[288]={};
    bool build(const uint8_t* lens,int n) {
      memset(count,0,sizeof(count)); for(int i=0;i<n;i++){if(lens[i]>15)return false;count[lens[i]]++;}
      int left=1;for(int l=1;l<=15;l++){left=(left<<1)-count[l];if(left<0)return false;}
      uint16_t off[16]={}; for(int l=1;l<15;l++)off[l+1]=off[l]+count[l];
      for(int i=0;i<n;i++)if(lens[i])symbol[off[lens[i]]++]=i;
      return true;
    }
    int decode(Bits& b) const {
      unsigned code=0,first=0,index=0;for(int l=1;l<=15;l++){code|=b.get(1);if(!b.ok)return -1;unsigned c=count[l];if(code>=first&&code-first<c)return symbol[index+code-first];index+=c;first=(first+c)<<1;code<<=1;}return -1;
    }
  };
  static bool inflate(const uint8_t* src,size_t n,uint8_t* dst,size_t limit,bool zlib) {
    if(zlib){if(n<6||(src[0]&15)!=8||(src[0]>>4)>7||((src[0]*256+src[1])%31)||(src[1]&32))return false;}
    const uint8_t* adler=zlib?src+n-4:nullptr;
    Bits b(src+(zlib?2:0),n-(zlib?6:0));size_t out=0;bool final=false;
    const uint16_t lb[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    const uint8_t lx[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    const uint16_t db[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    const uint8_t dx[]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    unsigned blocks=0;
    while(!final&&b.ok&&++blocks<65536){
      final=b.get(1);unsigned type=b.get(2);
      if(type==0){b.align();unsigned len=b.get(16),inv=b.get(16);if(!b.ok||(len^inv)!=65535||len>limit-out||len>b.n-b.pos)return false;memcpy(dst+out,b.p+b.pos,len);out+=len;b.pos+=len;continue;}
      if(type==3)return false;
      uint8_t lens[320]={};int nl=288,nd=32;
      if(type==1){for(int i=0;i<288;i++)lens[i]=i<144?8:i<256?9:i<280?7:8;for(int i=288;i<320;i++)lens[i]=5;}
      else {
        nl=257+b.get(5);nd=1+b.get(5);int nc=4+b.get(4);if(nl>286||nd>32)return false;
        const uint8_t order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
        uint8_t cl[19]={};for(int i=0;i<nc;i++)cl[order[i]]=b.get(3);
        Huff ch;if(!b.ok||!ch.build(cl,19))return false;
        for(int i=0;i<nl+nd;){int x=ch.decode(b);if(x<0)return false;if(x<16){lens[i++]=x;continue;}
          if(x==16&&i==0)return false;int rep=x==16?3+b.get(2):x==17?3+b.get(3):11+b.get(7),v=x==16?lens[i-1]:0;
          if(!b.ok||rep>nl+nd-i)return false;while(rep--)lens[i++]=v;
        }
      }
      Huff lit,dist;if(!lens[256]||!lit.build(lens,nl)||!dist.build(lens+nl,nd))return false;
      for(;;){int s=lit.decode(b);if(s<0)return false;if(s<256){if(out==limit)return false;dst[out++]=s;}
        else if(s==256)break;
        else {if(s>285)return false;int k=s-257;size_t len=lb[k]+b.get(lx[k]);int d=dist.decode(b);if(d<0||d>=30)return false;size_t back=db[d]+b.get(dx[d]);if(!b.ok||back>out||len>limit-out)return false;while(len--){dst[out]=dst[out-back];out++;}}
      }
      #ifdef ARDUINO
      delay(1);
      #endif
    }
    if(!final||!b.ok||out!=limit)return false;
    if(zlib){uint32_t a=1,c=0;for(size_t i=0;i<out;i++){a=(a+dst[i])%65521;c=(c+a)%65521;}if((c<<16|a)!=be32(adler))return false;}
    return true;
  }
  struct Entry {uint32_t off=0,comp=0,raw=0,check=0;uint16_t method=0,flags=0;int plate=0,rank=0;};
  static int plateName(const char* name,size_t len,int& rank){
    const char prefix[]="Metadata/plate_";size_t k=sizeof(prefix)-1;rank=0;
    if(len<=k||memcmp(name,prefix,k))return 0;int p=0;while(k<len&&name[k]>='0'&&name[k]<='9'){p=p*10+name[k++]-'0';if(p>99)return 0;}
    if(len-k==4&&!memcmp(name+k,".png",4))rank=2;
    else if(len-k==10&&!memcmp(name+k,"_small.png",10))rank=1;
    return rank&&p>0?p:0;
  }
  static bool central(const uint8_t* a,size_t n,uint32_t base,uint32_t total,int want,Entry& result){
    if(n<22)return false;size_t z=n-22;bool found=false;
    for(;;){if(le32(a+z)==0x06054b50u&&z+22+le16(a+z+20)==n){found=true;break;}if(!z)break;--z;}
    if(!found||le16(a+z+4)||le16(a+z+6)||le16(a+z+8)!=le16(a+z+10))return false;
    uint32_t cd=le32(a+z+16),size=le32(a+z+12);if(cd<base||cd>total||size>total-cd||cd-base>z||size>z-(cd-base))return false;
    size_t at=cd-base,end=at+size;int single=0;bool multi=false;result=Entry();
    while(at+46<=end){const uint8_t* h=a+at;if(le32(h)!=0x02014b50u)return false;size_t name=le16(h+28),step=46+name+le16(h+30)+le16(h+32);if(step>end-at)return false;
      int rank=0,p=plateName((const char*)h+46,name,rank);
      // Count plates from their .gcode entries too, not just image availability.
      const char pre[]="Metadata/plate_";size_t k=sizeof(pre)-1;int gp=0;
      if(name>k&&!memcmp(h+46,pre,k)){while(k<name&&h[46+k]>='0'&&h[46+k]<='9'&&gp<=99)gp=gp*10+h[46+k++]-'0';if(gp>99||name-k!=6||memcmp(h+46+k,".gcode",6))gp=0;}
      int seen=p?p:gp;if(seen){if(single&&single!=seen)multi=true;single=seen;}
      if(p&&(!want||p==want)&&rank>result.rank&&le32(h+20)>0&&le32(h+24)>0&&le32(h+20)<=256*1024u&&le32(h+24)<=256*1024u&&!(le16(h+8)&1)&&(le16(h+10)==0||le16(h+10)==8)){result.plate=p;result.rank=rank;result.flags=le16(h+8);result.method=le16(h+10);result.check=le32(h+16);result.comp=le32(h+20);result.raw=le32(h+24);result.off=le32(h+42);}
      at+=step;
    }
    return at==end&&result.rank&&(want||!multi)&&result.off<total&&result.comp<=total-result.off;
  }
  static bool prefix(const uint8_t* a,size_t n,int want,Entry& result){
    if(!want)return false;size_t at=0;result=Entry();
    while(at+30<=n){const uint8_t* h=a+at;if(le32(h)!=0x04034b50u)break;
      uint16_t flags=le16(h+6);size_t name=le16(h+26),extra=le16(h+28),head=30+name+extra;uint32_t comp=le32(h+18);
      if(flags&8||head>n-at||comp>n-at-head)break;
      int rank=0,p=plateName((const char*)h+30,name,rank);
      if(p==want&&rank>result.rank&&comp>0&&comp<=256*1024u&&le32(h+22)>0&&le32(h+22)<=256*1024u&&!(flags&1)&&(le16(h+8)==0||le16(h+8)==8)){result.plate=p;result.rank=rank;result.flags=flags;result.method=le16(h+8);result.check=le32(h+14);result.comp=comp;result.raw=le32(h+22);result.off=at;}
      at+=head+comp;
    }return result.rank!=0;
  }
  static bool extract(const uint8_t* h,size_t n,const Entry& e,uint8_t* out){
    if(n<30||le32(h)!=0x04034b50u||(e.flags&1)||e.method!=le16(h+8)||!e.comp||!e.raw)return false;
    size_t name=le16(h+26),head=30+name+le16(h+28);if(head>n||e.comp>n-head)return false;
    int rank=0;if(plateName((const char*)h+30,name,rank)!=e.plate||rank!=e.rank)return false;
    if(e.method==0){if(e.comp!=e.raw)return false;memcpy(out,h+head,e.raw);}
    else if(e.method==8){if(!inflate(h+head,e.comp,out,e.raw,false))return false;}else return false;
    return crc(out,e.raw)==e.check;
  }
  static uint8_t* alloc(size_t n){
    #ifdef ARDUINO
    return (uint8_t*)heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    #else
    return (uint8_t*)malloc(n);
    #endif
  }
  static int paeth(int a,int b,int c){int p=a+b-c,pa=abs(p-a),pb=abs(p-b),pc=abs(p-c);return pa<=pb&&pa<=pc?a:pb<=pc?b:c;}
  static bool png(const uint8_t* p,size_t n,uint16_t* dst){
    const uint8_t sig[]={137,80,78,71,13,10,26,10};if(n<33||memcmp(p,sig,8))return false;
    uint32_t w=be32(p+16),h=be32(p+20);int depth=p[24],type=p[25];
    if(be32(p+8)!=13||memcmp(p+12,"IHDR",4)||!w||!h||w>512||h>512||p[26]||p[27]||p[28])return false;
    int channels=type==6?4:type==2?3:type==4?2:type==0||type==3?1:0;
    if(!channels||!(depth==8||((type==3||type==0)&&(depth==1||depth==2||depth==4))))return false;
    size_t row=(w*channels*depth+7)/8,raw=(row+1)*h;if(raw>1100000)return false;
    uint8_t pal[768]={},alpha[256];memset(alpha,255,sizeof(alpha));size_t colors=0,used=0;
    uint8_t* zip=alloc(n);if(!zip)return false;
    bool iend=false,valid=true;size_t at=8;
    while(at+12<=n){uint32_t l=be32(p+at);if(l>n-at-12){valid=false;break;}const uint8_t* tag=p+at+4,*d=tag+4;
      if(crc(tag,4+l)!=be32(d+l)){valid=false;break;}
      if(!memcmp(tag,"PLTE",4)){if(l>768||!l||l%3){valid=false;break;}memcpy(pal,d,l);colors=l/3;}
      else if(!memcmp(tag,"tRNS",4)&&type==3){if(l>256){valid=false;break;}memcpy(alpha,d,l);}
      else if(!memcmp(tag,"tRNS",4)&&type!=3){/* unsupported transparent-key format */valid=false;break;}
      else if(!memcmp(tag,"IDAT",4)){if(l>n-used){valid=false;break;}memcpy(zip+used,d,l);used+=l;}
      else if(!memcmp(tag,"IEND",4)){iend=l==0;break;}
      at+=12+l;
    }
    uint8_t* pix=(valid&&iend&&used&&(type!=3||colors))?alloc(raw):nullptr;
    bool ok=pix&&inflate(zip,used,pix,raw,true);free(zip);if(!ok){free(pix);return false;}
    int bpp=(channels*depth+7)/8;
    for(uint32_t y=0;y<h&&ok;y++){uint8_t* r=pix+y*(row+1);int f=*r++;if(f>4){ok=false;break;}
      for(size_t i=0;i<row;i++){int a=i>=(size_t)bpp?r[i-bpp]:0,b=0,c=0;
        const uint8_t* prev=y?pix+(y-1)*(row+1)+1:nullptr;
        b=prev?prev[i]:0;c=prev&&i>=(size_t)bpp?prev[i-bpp]:0;
        r[i]=(uint8_t)(r[i]+(f==1?a:f==2?b:f==3?(a+b)/2:f==4?paeth(a,b,c):0));
      }
    }
    const uint8_t bgR=24,bgG=36,bgB=41;for(int i=0;i<W*H;i++)dst[i]=0x1925;
    int dw=W,dh=(int)((uint64_t)h*W/w);if(dh>H){dh=H;dw=(int)((uint64_t)w*H/h);}if(dw<1)dw=1;if(dh<1)dh=1;
    for(int y=0;ok&&y<dh;y++){const uint8_t* r=pix+(uint32_t)((uint64_t)y*h/dh)*(row+1)+1;for(int x=0;x<dw;x++){uint32_t sx=(uint64_t)x*w/dw;int R=0,G=0,B=0,A=255;
        if(type==6||type==2){const uint8_t* d=r+sx*channels;R=d[0];G=d[1];B=d[2];if(type==6)A=d[3];}
        else if(type==4){R=G=B=r[sx*2];A=r[sx*2+1];}
        else {unsigned v=depth==8?r[sx]:(r[sx*depth/8]>>(8-depth-(sx*depth%8)))&((1<<depth)-1);if(type==3){if(v>=colors){ok=false;break;}R=pal[v*3];G=pal[v*3+1];B=pal[v*3+2];A=alpha[v];}else R=G=B=v*255/((1<<depth)-1);}
        R=(R*A+bgR*(255-A)+127)/255;G=(G*A+bgG*(255-A)+127)/255;B=(B*A+bgB*(255-A)+127)/255;
        dst[(y+(H-dh)/2)*W+x+(W-dw)/2]=(R>>3)<<11|(G>>2)<<5|(B>>3);
      }
    }
    free(pix);return ok;
  }
};

// Read-only FTPS: implicit TLS on 990, encrypted data channel, TLS session reuse.
// Local printer certificate not verified (same trust model as V5 MQTT).
class PreviewFTPS {
  struct Conn {
    mbedtls_net_context net;mbedtls_ssl_context ssl;
    Conn(){mbedtls_net_init(&net);mbedtls_ssl_init(&ssl);}
    ~Conn(){mbedtls_ssl_free(&ssl);mbedtls_net_free(&net);}
    bool tcp(const char* ip,uint16_t port){
      net.fd=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(net.fd<0)return false;
      if(mbedtls_net_set_nonblock(&net)!=0)return false;
      sockaddr_in a={};a.sin_family=AF_INET;a.sin_port=htons(port);if(inet_pton(AF_INET,ip,&a.sin_addr)!=1)return false;
      int r=::connect(net.fd,(sockaddr*)&a,sizeof(a));if(r==0)return true;if(errno!=EINPROGRESS&&errno!=EWOULDBLOCK)return false;
      fd_set w;FD_ZERO(&w);FD_SET(net.fd,&w);timeval tv={3,0};
      if(select(net.fd+1,nullptr,&w,nullptr,&tv)<=0)return false;
      int err=0;socklen_t n=sizeof(err);return getsockopt(net.fd,SOL_SOCKET,SO_ERROR,&err,&n)==0&&err==0;
    }
    bool tls(mbedtls_ssl_config& cfg,const char* host,mbedtls_ssl_session* sess,uint32_t deadline) {
      if(mbedtls_ssl_setup(&ssl,&cfg)!=0||mbedtls_ssl_set_hostname(&ssl,host)!=0)return false;
      if(sess&&mbedtls_ssl_set_session(&ssl,sess)!=0)return false;
      mbedtls_ssl_set_bio(&ssl,&net,mbedtls_net_send,mbedtls_net_recv,nullptr);
      uint32_t start=millis();while((int32_t)(deadline-millis())>0&&millis()-start<6500){
        int r=mbedtls_ssl_handshake(&ssl);if(r==0)return true;if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE)return false;delay(5);
      }return false;
    }
    int read(uint8_t* b,size_t n,uint32_t deadline){
      uint32_t start=millis();while((int32_t)(deadline-millis())>0&&millis()-start<4500){
        int r=mbedtls_ssl_read(&ssl,b,n);if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE)return r;delay(4);
      }return -1;
    }
    bool write(const char* p,size_t n,uint32_t deadline){
      uint32_t start=millis();while(n&&(int32_t)(deadline-millis())>0&&millis()-start<4500){int r=mbedtls_ssl_write(&ssl,(const uint8_t*)p,n);if(r>0){p+=r;n-=r;}else if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE)return false;else delay(4);}return n==0;
    }
  };
  mbedtls_ssl_config cfg;
  #if ESP_IDF_VERSION_MAJOR < 6
  mbedtls_entropy_context entropy;mbedtls_ctr_drbg_context rng;
  #endif
  mbedtls_ssl_session session;Conn control;
  bool ready=false,resumable=false;
  const char* host;uint32_t deadline;
  char reply[512]={};
  int readReply(){
    int expect=-1;
    for(int lines=0;lines<32;lines++){
      size_t n=0;bool newline=false;
      while(n+1<sizeof(reply)){uint8_t c;int r=control.read(&c,1,deadline);if(r!=1)return -1;if(c=='\n'){newline=true;break;}if(c!='\r')reply[n++]=c;}
      reply[n]=0;if(!newline)return -1;
      if(n<3||reply[0]<'0'||reply[0]>'9'||reply[1]<'0'||reply[1]>'9'||reply[2]<'0'||reply[2]>'9')continue;
      int code=(reply[0]-'0')*100+(reply[1]-'0')*10+reply[2]-'0';
      if(expect<0){if(n>=4&&reply[3]=='-')expect=code;else return code;}
      else if(code==expect&&n>=4&&reply[3]==' ')return code;
    }return -1;
  }
  int cmd(const char* op,const char* arg=nullptr){
    char line[360];int n=arg?snprintf(line,sizeof(line),"%s %s\r\n",op,arg):snprintf(line,sizeof(line),"%s\r\n",op);
    if(n<0||n>=(int)sizeof(line)||!control.write(line,n,deadline))return -1;return readReply();
  }
public:
  PreviewFTPS(const char* ip,uint32_t end):host(ip),deadline(end){
    mbedtls_ssl_config_init(&cfg);mbedtls_ssl_session_init(&session);
    #if ESP_IDF_VERSION_MAJOR < 6
    mbedtls_entropy_init(&entropy);mbedtls_ctr_drbg_init(&rng);
    #endif
  }
  ~PreviewFTPS(){mbedtls_ssl_free(&control.ssl);mbedtls_ssl_init(&control.ssl);mbedtls_net_free(&control.net);mbedtls_net_init(&control.net);mbedtls_ssl_session_free(&session);mbedtls_ssl_config_free(&cfg);
    #if ESP_IDF_VERSION_MAJOR < 6
    mbedtls_ctr_drbg_free(&rng);mbedtls_entropy_free(&entropy);
    #endif
  }
  bool login(const char* password){
    // Core 4.0.0 uses ESP-IDF 6.x / Mbed TLS 4.x with PSA RNG.
    #if ESP_IDF_VERSION_MAJOR >= 6
      if(psa_crypto_init()!=PSA_SUCCESS)return false;
    #else
      if(mbedtls_ctr_drbg_seed(&rng,mbedtls_entropy_func,&entropy,(const unsigned char*)"A1Preview",9)!=0)return false;
    #endif
    if(mbedtls_ssl_config_defaults(&cfg,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT)!=0)return false;
    #if ESP_IDF_VERSION_MAJOR < 6
      mbedtls_ssl_conf_rng(&cfg,mbedtls_ctr_drbg_random,&rng);
    #endif
    mbedtls_ssl_conf_authmode(&cfg,MBEDTLS_SSL_VERIFY_NONE);
    #if ESP_IDF_VERSION_MAJOR >= 6 || MBEDTLS_VERSION_NUMBER >= 0x03040000
      mbedtls_ssl_conf_max_tls_version(&cfg,MBEDTLS_SSL_VERSION_TLS1_2);
      mbedtls_ssl_conf_min_tls_version(&cfg,MBEDTLS_SSL_VERSION_TLS1_2);
    #else
      mbedtls_ssl_conf_max_version(&cfg,MBEDTLS_SSL_MAJOR_VERSION_3,MBEDTLS_SSL_MINOR_VERSION_3);
      mbedtls_ssl_conf_min_version(&cfg,MBEDTLS_SSL_MAJOR_VERSION_3,MBEDTLS_SSL_MINOR_VERSION_3);
    #endif
    if(!control.tcp(host,990)||!control.tls(cfg,host,nullptr,deadline)||readReply()!=220)return false;
    int u=cmd("USER","bblp");if(u!=230&&(u!=331||cmd("PASS",password)!=230))return false;
    if(cmd("PBSZ","0")!=200||cmd("PROT","P")!=200||cmd("TYPE","I")!=200)return false;
    resumable=mbedtls_ssl_get_session(&control.ssl,&session)==0;
    ready=true;return true;
  }
  uint32_t size(const char* path){
    if(!ready||cmd("SIZE",path)!=213)return 0;char* end=nullptr;unsigned long v=strtoul(reply+4,&end,10);
    return end!=reply+4&&v>0&&v<=200000000UL?(uint32_t)v:0;
  }
  bool range(const char* path,uint32_t off,uint8_t* dest,size_t len,bool eof){
    if(!ready||!len)return false;
    if(cmd("PASV")!=227)return false;
    const char* tuple=strchr(reply,'(');int a,b,c,d,p,q;
    if(!tuple||sscanf(tuple+1,"%d,%d,%d,%d,%d,%d",&a,&b,&c,&d,&p,&q)!=6||p<0||p>255||q<0||q>255||p*256+q<1024)return false;
    // Ignore PASV host: some firmwares report 0.0.0.0, and never connect to a different host.
    Conn data;if(!data.tcp(host,(uint16_t)(p*256+q)))return false;
    if(off){char pos[16];snprintf(pos,sizeof(pos),"%lu",(unsigned long)off);if(cmd("REST",pos)!=350)return false;}
    int r=cmd("RETR",path);if(r!=150&&r!=125)return false;
    if(!data.tls(cfg,host,resumable?&session:nullptr,deadline))return false;
    size_t done=0;while(done<len){int n=data.read(dest+done,(len-done)>4096?4096:len-done,deadline);if(n<=0)return false;done+=n;delay(1);}
    if(eof){
      uint8_t extra;int n=data.read(&extra,1,deadline);
      if(n!=0&&n!=MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY
      #ifdef MBEDTLS_ERR_SSL_CONN_EOF
      &&n!=MBEDTLS_ERR_SSL_CONN_EOF
      #endif
      )return false;
      mbedtls_net_free(&data.net);int final=readReply();return final==226||final==250;
    }
    // Partial ranges close both channels on destruction rather than reusing a pending transfer.
    return true;
  }
};

class PreviewWorker {
public:
  struct Job {uint32_t id;char ip[64],code[32],file[256],url[256],gcode[256],name[256];int plate;};
  struct Result {uint32_t id;uint16_t* pixels;int result;int plate;};
  enum {OK=0,NO_PSRAM,NO_MEMORY,FTP_LOGIN,FILE_MISSING,TRANSFER,NO_PLATE,BAD_IMAGE};
  static QueueHandle_t& queue(){static QueueHandle_t q=nullptr;return q;}
  static const char* label(int code){
    switch(code){case OK:return "Image ready";case NO_PSRAM:return "Enable PSRAM";case NO_MEMORY:return "Not enough memory";case FTP_LOGIN:return "FTPS login failed";case FILE_MISSING:return "3MF not accessible";case TRANSFER:return "FTPS read failed";case NO_PLATE:return "Plate preview not found";case BAD_IMAGE:return "Unsupported / invalid PNG";default:return "Waiting for preview";}
  }
  static int plate(const char* str){
    const char* p=strstr(str,"plate_");if(!p)return 0;p+=6;int n=0;while(*p>='0'&&*p<='9'){n=n*10+*p++-'0';if(n>99)return 0;}return n&&strncmp(p,".gcode",6)==0?n:0;
  }
  static bool safePath(String& s){
    s.trim();if(s.startsWith("file:///sdcard/"))s=s.substring(14);else if(s.startsWith("ftp:///"))s=s.substring(6);
    if(s.startsWith("/sdcard/"))s=s.substring(7);
    if(s.indexOf("://")>=0||s.indexOf("..")>=0||s.indexOf('\\')>=0||!s.length()||s.length()>230||!s.endsWith(".3mf"))return false;
    for(unsigned i=0;i<s.length();i++)if((uint8_t)s[i]<32||s[i]==127)return false;
    if(s[0]!='/')s="/"+s;return true;
  }
  static bool fetch(const Job& j,uint32_t deadline,const String& path,uint32_t off,uint8_t* dest,size_t n,bool eof){
    PreviewFTPS ftp(j.ip,deadline);return ftp.login(j.code)&&ftp.range(path.c_str(),off,dest,n,eof);
  }
  static int perform(const Job& j,Result& r){
    if(!psramFound())return NO_PSRAM;
    if(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<70000||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)<18000)return NO_MEMORY;
    uint32_t deadline=millis()+45000,total=0;String path;
    String options[15];int count=0;
    for(const char* item:{j.file,j.url,j.gcode}){String p(item);if(safePath(p))options[count++]=p;}
    String base(j.name);base.trim();int slash=base.lastIndexOf('/');if(slash>=0)base=base.substring(slash+1);
    if(base.endsWith(".gcode.3mf"))base.remove(base.length()-10);else if(base.endsWith(".3mf"))base.remove(base.length()-4);else if(base.endsWith(".gcode"))base.remove(base.length()-6);
    if(base.length()&&base!="--"){
      for(const char* dir:{"/","/cache/","/model/"})for(const char* suffix:{".gcode.3mf",".3mf"}){
        String p=String(dir)+base+suffix;if(count<15&&safePath(p))options[count++]=p;
      }
      if(base.indexOf(' ')>=0){
        base.replace(" ","_");
        for(const char* dir:{"/","/cache/","/model/"})for(const char* suffix:{".gcode.3mf",".3mf"}){
          String p=String(dir)+base+suffix;if(count<15&&safePath(p))options[count++]=p;
        }
      }
    }
    if(!count)return FILE_MISSING;
    {
      PreviewFTPS ftp(j.ip,deadline);if(!ftp.login(j.code))return FTP_LOGIN;
      for(int i=0;i<count&&(int32_t)(deadline-millis())>0;i++){
        bool dup=false;for(int k=0;k<i;k++)if(options[i]==options[k])dup=true;if(dup)continue;
        uint32_t n=ftp.size(options[i].c_str());if(n){total=n;path=options[i];break;}
      }
    }
    if(!total)return FILE_MISSING;
    const size_t CAP=512*1024,TAIL=128*1024,MAXPNG=256*1024;
    uint32_t off=total<=CAP?0:total-TAIL;size_t n=total-off;
    uint8_t* buf=PreviewCodec::alloc(n);if(!buf)return NO_MEMORY;
    bool got=fetch(j,deadline,path,off,buf,n,true);
    PreviewCodec::Entry e;bool found=got&&PreviewCodec::central(buf,n,off,total,j.plate,e);
    if(!found&&total>CAP&&j.plate){
      // Some printers reject REST or central directory may be larger than the tail.
      free(buf);off=0;n=CAP;buf=PreviewCodec::alloc(n);if(!buf)return NO_MEMORY;
      got=fetch(j,deadline,path,0,buf,n,false);found=got&&PreviewCodec::prefix(buf,n,j.plate,e);
    }
    if(!found){free(buf);return got?NO_PLATE:TRANSFER;}
    if(!e.comp||!e.raw||e.raw>MAXPNG||e.comp>MAXPNG||e.off>=total){free(buf);return BAD_IMAGE;}
    // Read local header and compressed PNG only if not already cached.
    uint32_t need=(uint32_t)e.comp+30+4096;
    bool cached=false;
    if(e.off>=off&&e.off-off<=n&&n-(e.off-off)>=30){const uint8_t* h=buf+e.off-off;size_t header=30+PreviewCodec::le16(h+26)+PreviewCodec::le16(h+28);cached=header<=n-(e.off-off)&&e.comp<=n-(e.off-off)-header;}
    if(!cached){
      free(buf);off=e.off;n=(uint32_t)need<total-off?need:total-off;buf=PreviewCodec::alloc(n);if(!buf)return NO_MEMORY;
      if(!fetch(j,deadline,path,off,buf,n,off+n==total)){free(buf);return TRANSFER;}
    }
    uint8_t* png=PreviewCodec::alloc(e.raw);if(!png){free(buf);return NO_MEMORY;}
    bool ok=PreviewCodec::extract(buf+e.off-off,n-(e.off-off),e,png);free(buf);
    if(!ok){free(png);return BAD_IMAGE;}
    r.pixels=(uint16_t*)PreviewCodec::alloc(PreviewCodec::W*PreviewCodec::H*2);
    if(!r.pixels){free(png);return NO_MEMORY;}
    ok=PreviewCodec::png(png,e.raw,r.pixels);free(png);
    if(!ok){free(r.pixels);r.pixels=nullptr;return BAD_IMAGE;}
    r.plate=e.plate;return OK;
  }
  static void run(void* arg){
    Job* j=(Job*)arg;Result r={j->id,nullptr,FILE_MISSING,0};
    r.result=perform(*j,r);memset(j->code,0,sizeof(j->code));delete j;
    xQueueSend(queue(),&r,portMAX_DELAY);vTaskDelete(nullptr);
  }
  static bool launch(Job* job){
    if(!queue())queue()=xQueueCreate(1,sizeof(Result));
    if(!queue())return false;
    return xTaskCreate(run,"PrintPreview",16384,job,1,nullptr)==pdPASS;
  }
};

// Only loop() owns UI state and pixel cache. The worker returns an immutable
// result through a queue and never touches MQTT, TFT, or Preferences.
String previewFile,previewUrl,previewGcode,previewParam,previewName,previewTask,previewSubtask;
String previewLastState="WAITING";
uint32_t previewGeneration=1,previewMetaAt=0;
bool previewBusy=false,previewAttempted=false;
uint8_t previewAttempts=0;
uint32_t previewTryAt=0;
uint16_t* previewPixels=nullptr;
int previewResult=-1, previewPlate=0;

bool isPreviewJob(const String& state) {
  return state=="RUNNING"||state=="PREPARE"||state=="PREPARING"||state=="PAUSE"||state=="SLICING";
}
void invalidatePreview() {
  ++previewGeneration;free(previewPixels);previewPixels=nullptr;
  previewPlate=0;previewAttempted=false;previewAttempts=0;previewTryAt=0;previewResult=-1;previewMetaAt=millis();uiDirty=true;
}
void resetPreview() {
  invalidatePreview();previewFile="";previewUrl="";previewGcode="";previewParam="";previewName="";
  previewTask="";previewSubtask="";previewLastState="WAITING";
}
bool setPreviewField(String& dest,JsonVariantConst v) {
  if(!v.is<const char*>()&&!v.is<long>()&&!v.is<unsigned long>())return false;
  String val=v.as<String>();if(val.length()>255||val==dest||!val.length())return false;
  dest=val;return true;
}
void mergePreview(JsonObjectConst p) {
  String state=printer.state;
  bool starting=isPreviewJob(state)&&!isPreviewJob(previewLastState);
  // Idle->active and task ID changes invalidate all prior job metadata.
  String task=p["task_id"].isNull()?String(""):p["task_id"].as<String>();
  String sub=p["subtask_id"].isNull()?String(""):p["subtask_id"].as<String>();
  String name=p["subtask_name"].isNull()?String(""):p["subtask_name"].as<String>();
  if(starting||(isPreviewJob(state)&&name.length()&&previewName.length()&&name!=previewName)||(task.length()&&previewTask.length()&&task!=previewTask)||(sub.length()&&previewSubtask.length()&&sub!=previewSubtask))resetPreview();
  if(state=="IDLE"){
    if(previewLastState!=state)resetPreview();
    previewLastState=state;return;
  }
  previewLastState=state;
  bool changed=false;
  changed|=setPreviewField(previewFile,p["file"]);changed|=setPreviewField(previewUrl,p["url"]);
  changed|=setPreviewField(previewGcode,p["gcode_file"]);changed|=setPreviewField(previewParam,p["param"]);changed|=setPreviewField(previewName,p["subtask_name"]);
  changed|=setPreviewField(previewTask,p["task_id"]);changed|=setPreviewField(previewSubtask,p["subtask_id"]);
  if(changed&&isPreviewJob(state))invalidatePreview();
}
void servicePreview(){
  PreviewWorker::Result r;
  if(PreviewWorker::queue()&&xQueueReceive(PreviewWorker::queue(),&r,0)==pdTRUE){
    previewBusy=false;
    if(r.id==previewGeneration&&printerOnline()){free(previewPixels);previewPixels=r.pixels;previewPlate=r.plate;previewResult=r.result;uiDirty=true;Serial.println(String("Preview: ")+PreviewWorker::label(r.result));}
    else free(r.pixels);
  }
  bool retryable=previewResult==PreviewWorker::TRANSFER||previewResult==PreviewWorker::FILE_MISSING||previewResult==PreviewWorker::NO_MEMORY;
  if(previewAttempted&&!previewBusy&&!previewPixels&&retryable&&previewAttempts<3&&
     millis()-previewTryAt>=45000UL*(uint32_t)previewAttempts)previewAttempted=false;
  if(safeMode75||otaPending75||fleetBusy75||telegramBusy||previewBusy||previewAttempted||!spriteReady||!printerOnline()||!stateSeen||!isPreviewJob(printer.state)||
     otaArmed()||otaWriting||pendingAction!=NO_ACTION||inFlight!=PRINT_NONE||millis()-previewMetaAt<1500)return;
  if(!previewName.length()&&!previewGcode.length()&&!previewFile.length()&&!previewUrl.length())return;
  previewAttempted=true;previewTryAt=millis();++previewAttempts;uiDirty=true;
  if(!psramFound()){previewResult=PreviewWorker::NO_PSRAM;return;}
  PreviewWorker::Job* j=new(std::nothrow) PreviewWorker::Job();
  if(!j){previewResult=PreviewWorker::NO_MEMORY;return;}
  j->id=previewGeneration;snprintf(j->ip,sizeof(j->ip),"%s",PRINTER_IP);snprintf(j->code,sizeof(j->code),"%s",ACCESS_CODE);
  previewFile.toCharArray(j->file,sizeof(j->file));previewUrl.toCharArray(j->url,sizeof(j->url));
  previewGcode.toCharArray(j->gcode,sizeof(j->gcode));previewName.toCharArray(j->name,sizeof(j->name));
  j->plate=PreviewWorker::plate(j->gcode);if(!j->plate)j->plate=PreviewWorker::plate(previewParam.c_str());
  if(!PreviewWorker::launch(j)){memset(j->code,0,sizeof(j->code));delete j;previewResult=PreviewWorker::NO_MEMORY;return;}
  previewBusy=true;previewResult=-1;
}
bool previewReady(){return printerOnline()&&previewPixels!=nullptr;}

