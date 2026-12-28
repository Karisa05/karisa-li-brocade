// Hainan Li Brocade Gallery (042) - C++ backend by Karisa
// Simple HTTP server, no extra libraries. The permission rule is enforced HERE (backend).
#include <bits/stdc++.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
using namespace std;

struct Work { int id; string title, theme, tech, source, creator, perm; int pat; };
vector<Work> W; int nextId = 1;
const string DB = "data2.txt";
string AUSER, APASS, TOKEN;   // login (demo account)

string clean(string s){ for(char&c:s) if(c=='|'||c=='\n'||c=='\r') c=' '; return s; }
string esc(const string&s){ string o; for(char c:s){ if(c=='"'||c=='\\') o+='\\'; if(c=='\n') o+=' '; else o+=c; } return o; }
string urldec(const string&s){ string o; for(size_t i=0;i<s.size();i++){
  if(s[i]=='+') o+=' ';
  else if(s[i]=='%'&&i+2<s.size()){ o+=(char)stoi(s.substr(i+1,2),0,16); i+=2; }
  else o+=s[i]; } return o; }
map<string,string> form(const string&q){ map<string,string> m; stringstream ss(q); string p;
  while(getline(ss,p,'&')){ auto e=p.find('='); if(e!=string::npos) m[p.substr(0,e)]=urldec(p.substr(e+1)); } return m; }

void save(){ ofstream f(DB); for(auto&w:W) f<<w.id<<'|'<<w.title<<'|'<<w.theme<<'|'<<w.tech<<'|'<<w.source<<'|'<<w.creator<<'|'<<w.perm<<'|'<<w.pat<<'\n'; }
void add(string t,string th,string te,string so,string cr,string pe,int pat){
  W.push_back({nextId++,clean(t),clean(th),clean(te),clean(so),clean(cr),pe=="public"?"public":"class",pat}); }
void load(){ ifstream f(DB); string l;
  while(getline(f,l)){ vector<string> v; stringstream ss(l); string p; while(getline(ss,p,'|')) v.push_back(p);
    if(v.size()<8) continue; W.push_back({stoi(v[0]),v[1],v[2],v[3],v[4],v[5],v[6],stoi(v[7])}); nextId=max(nextId,stoi(v[0])+1); }
  if(W.empty()){
    add("蛙纹 Frog Motif","Animal","蛙被视为繁衍与祖先的象征，常画成几何化的菱形 The frog symbolises fertility and ancestors, often drawn as stylised diamonds","示例：黎族筒裙纹样（课堂示意）Sample: Li tube-skirt pattern (class illustration)","Karisa (Curator)","public",0);
    add("蛙纹 Frog Motif","Animal","同名纹样的另一件作品：被面上的蛙纹 Same name, a different work: frog pattern on a bedspread","示例：黎单（被面）资料 Sample: Li bedspread (黎单) record","Mei Lin","class",0);
    add("人形纹 Human Figure Motif","Ritual","抽象的人形，常与祖先崇拜相联系 Abstract human figures, often linked to ancestor veneration","示例：博物馆藏品卡 Sample: museum collection card","Ayu Hua","class",3);
    add("水波纹 Water Wave Motif","Nature","重复的波浪线，表现河流与海水 Repeating wavy lines for rivers and the sea","示例：海南田野笔记 Sample: Hainan field notes","Lan Xiu","class",1);
    add("木棉花纹 Kapok Flower Motif","Plant","木棉是海南常见树木，花朵被绣成圆形花瓣 Kapok is a common Hainan tree; its flowers are stitched as round petals","示例：村落档案 Sample: village archive","Karisa (Curator)","public",2);
    add("鸟纹 Bird Motif","Animal","用折线概括展开的鸟翅 Zigzag lines suggest spread wings","示例：访谈记录 Sample: interview record","Karisa (Curator)","public",4);
    add("双面绣花纹 Double-sided Embroidery Flower","Plant","哈支系以双面绣闻名，正反两面图案相同 The Ha branch is known for double-sided embroidery, same pattern on both sides","示例：工艺说明卡 Sample: craft card","Mei Lin","class",2);
    add("龙被纹样 Dragon Quilt Pattern","Ritual","龙被是黎锦名品，历史上被视为珍贵织物 The dragon quilt is a famed Li brocade, historically a prized textile","示例：历史文献摘要 Sample: historical record summary","Ayu Hua","class",3);
    save(); } }

string toJson(const string&mode,const string&theme,const string&q){
  string o="["; bool first=true;
  for(auto&w:W){
    if(!theme.empty()&&theme!="Semua"&&w.theme!=theme) continue;
    if(!q.empty()&&(w.title+w.tech).find(q)==string::npos) continue;
    bool lock=(mode=="public"&&w.perm=="class");   // PERMISSION RULE
    if(!first) o+=","; first=false;
    o+="{\"id\":"+to_string(w.id)+",\"title\":\""+esc(w.title)+"\",\"theme\":\""+esc(w.theme)+"\",\"tech\":\""+esc(w.tech)+"\"";
    o+=",\"perm\":\""+w.perm+"\",\"locked\":"+(lock?"true":"false");
    o+=",\"pat\":"+to_string(lock?-1:w.pat);
    o+=",\"creator\":\""+(lock?string(""):esc(w.creator))+"\",\"source\":\""+(lock?string(""):esc(w.source))+"\"}"; }
  return o+"]"; }

void reply(int fd,int code,const string&type,const string&body,const string&extra=""){
  string r="HTTP/1.1 "+to_string(code)+" OK\r\nContent-Type: "+type+"; charset=utf-8\r\nContent-Length: "+to_string(body.size())+"\r\nConnection: close\r\n"+extra+"\r\n"+body;
  size_t s=0; while(s<r.size()){ ssize_t n=write(fd,r.data()+s,r.size()-s); if(n<=0) break; s+=n; } }

string readFile(const string&p){ ifstream f(p,ios::binary); stringstream b; b<<f.rdbuf(); return b.str(); }

void handle(int fd){
  string req; char buf[4096]; size_t hend=string::npos;
  while((hend=req.find("\r\n\r\n"))==string::npos){ ssize_t n=read(fd,buf,sizeof buf); if(n<=0) return; req.append(buf,n); }
  string head=req.substr(0,hend), low=head; for(char&c:low) c=tolower(c);
  size_t cl=0, p=low.find("content-length:"); if(p!=string::npos) cl=stoul(low.substr(p+15));
  while(req.size()<hend+4+cl){ ssize_t n=read(fd,buf,sizeof buf); if(n<=0) break; req.append(buf,n); }
  string body=req.substr(hend+4);
  stringstream ls(head); string method,target; ls>>method>>target;
  string path=target, qs; auto qp=target.find('?'); if(qp!=string::npos){ path=target.substr(0,qp); qs=target.substr(qp+1); }
  try{
    bool ok=low.find("tk="+TOKEN)!=string::npos;   // logged in?
    if(method=="POST"&&path=="/api/login"){ auto m=form(body);
      if(m["u"]==AUSER&&m["p"]==APASS) reply(fd,200,"application/json","{\"ok\":true}","Set-Cookie: tk="+TOKEN+"; Path=/; HttpOnly; SameSite=Lax; Max-Age=86400\r\n");
      else reply(fd,401,"application/json","{\"ok\":false}");
      return; }
    if(path.rfind("/api/",0)==0&&!ok){ reply(fd,401,"application/json","{\"error\":\"login\"}"); return; }
    if(method=="GET"&&path=="/api/works"){ auto m=form(qs); reply(fd,200,"application/json",toJson(m["mode"],m["theme"],m["q"])); }
    else if(method=="POST"&&path=="/api/add"){ auto m=form(body);
      if(m["title"].empty()){ reply(fd,400,"application/json","{\"ok\":false}"); return; }
      add(m["title"],m["theme"].empty()?"Alam":m["theme"],m["tech"],m["source"],m["creator"].empty()?"Karisa (Curator)":m["creator"],m["perm"],rand()%6); save(); reply(fd,200,"application/json","{\"ok\":true}"); }
    else if(method=="POST"&&path=="/api/toggle"){ int id=stoi(form(body)["id"]);
      for(auto&w:W) if(w.id==id) w.perm=(w.perm=="public"?"class":"public"); save(); reply(fd,200,"application/json","{\"ok\":true}"); }
    else if(method=="POST"&&path=="/api/delete"){ int id=stoi(form(body)["id"]);
      W.erase(remove_if(W.begin(),W.end(),[&](Work&w){return w.id==id;}),W.end()); save(); reply(fd,200,"application/json","{\"ok\":true}"); }
    else if(method=="GET"&&(path=="/"||path=="/index.html")) reply(fd,200,"text/html",readFile("index.html"));
    else reply(fd,404,"text/plain","Not found");
  }catch(...){ reply(fd,400,"text/plain","Bad request"); } }

int main(){
  srand(time(0)); load();
  const char*u=getenv("APP_USER"),*p=getenv("APP_PASS");
  AUSER=u?u:"karisa"; APASS=p?p:"Lijin2026"; TOKEN="k"+to_string(hash<string>{}(AUSER+":"+APASS+":li"));
  int port=getenv("PORT")?atoi(getenv("PORT")):8080;
  int s=socket(AF_INET,SOCK_STREAM,0); int one=1; setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
  sockaddr_in a{}; a.sin_family=AF_INET; a.sin_addr.s_addr=INADDR_ANY; a.sin_port=htons(port);
  if(bind(s,(sockaddr*)&a,sizeof a)<0||listen(s,16)<0){ perror("failed"); return 1; }
  cout<<"Server running at http://localhost:"<<port<<endl;
  while(true){ int c=accept(s,nullptr,nullptr); if(c<0) continue; handle(c); close(c); } }
