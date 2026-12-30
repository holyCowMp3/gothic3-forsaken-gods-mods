/* Installer for the Gothic 3 Forsaken Gods mods. Window by default; for scripts:
   Gothic3Mods.exe /install|/remove [perf] [map] [voice] [/dir "X:\game folder"]   (exit code 0 = done, text goes to Gothic3Mods.log) */
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef u16 wc; typedef void*H;
#define A __stdcall
#define W __declspec(dllimport)
W H A GetModuleHandleW(const wc*); W u32 A GetModuleFileNameW(H,wc*,u32); W const wc*A GetCommandLineW(void); W void A ExitProcess(u32); W u32 A GetLastError(void); W u16 A GetUserDefaultUILanguage(void);
W H A CreateFileW(const wc*,u32,u32,void*,u32,u32,H); W int A ReadFile(H,void*,u32,u32*,void*); W int A WriteFile(H,const void*,u32,u32*,void*); W int A CloseHandle(H); W u32 A SetFilePointer(H,long,long*,u32); W u32 A GetFileSize(H,u32*);
W int A CopyFileW(const wc*,const wc*,int); W int A MoveFileExW(const wc*,const wc*,u32); W int A DeleteFileW(const wc*); W u32 A GetFileAttributesW(const wc*); W int A SetFileAttributesW(const wc*,u32); W int A CreateDirectoryW(const wc*,void*); W int A WideCharToMultiByte(u32,u32,const wc*,int,char*,int,void*,void*);
W int A MessageBoxW(H,const wc*,const wc*,u32); W int __cdecl wsprintfW(wc*,const wc*,...); W u16 A RegisterClassW(const void*); W H A CreateWindowExW(u32,const wc*,const wc*,u32,int,int,int,int,H,H,H,void*); W int A GetMessageW(void*,H,u32,u32); W int A TranslateMessage(void*); W int A DispatchMessageW(void*); W int A IsDialogMessageW(H,void*);
W int A DefWindowProcW(H,u32,u32,int); W void A PostQuitMessage(int); W int A SendMessageW(H,u32,u32,int); W int A SetWindowTextW(H,const wc*); W int A GetWindowTextW(H,wc*,int); W H A LoadCursorW(H,const wc*); W int A EnableWindow(H,int); W int A UpdateWindow(H); W int A ShowWindow(H,int); W int A GetSystemMetrics(int);
W long A RegOpenKeyExW(H,const wc*,u32,u32,H*); W long A RegQueryValueExW(H,const wc*,void*,u32*,void*,u32*); W long A RegCloseKey(H);
W H A SHBrowseForFolderW(void*); W int A SHGetPathFromIDListW(H,wc*); W const wc**A CommandLineToArgvW(const wc*,int*); W void A CoTaskMemFree(void*); W long A CoInitialize(void*); W H A GetStockObject(int);
void*__cdecl memset(void*d,int c,u32 n){volatile u8*p=d;while(n--)*p++=(u8)c;return d;} void*__cdecl memcpy(void*d,const void*s,u32 n){volatile u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
#define P 1040
static int uk; static wc src[P],dir[P],logt[4096]; static int ll;
#define T(u,e) (uk?u:e)
static int len(const wc*s){int n=0;while(s[n])n++;return n;}
static void cat(wc*o,const wc*a,const wc*b){int n=0;while(*a&&n<P-1)o[n++]=*a++;while(*b&&n<P-1)o[n++]=*b++;o[n]=0;}
static int eq(const wc*a,const wc*b){for(;*a&&*a==*b;a++,b++);return *a==*b;}
static void say(const wc*a,const wc*b){int n=len(a)+len(b);if(ll+n+3>4096)return;while(*a)logt[ll++]=*a++;while(*b)logt[ll++]=*b++;logt[ll++]='\r';logt[ll++]='\n';logt[ll]=0;}
static int is(const wc*f){return GetFileAttributesW(f)!=~0u;}
#define GF(v,n) wc v[P];cat(v,dir,n)
#define SF(v,n) wc v[P];cat(v,src,n)
static int err(const wc*what){wc b[P+80];wsprintfW(b,T(L"Помилка %u: ",L"Error %u: "),GetLastError());say(b,what);return 0;}
/* copy through a temporary file, so that a full disk never leaves half a file */
static int put(const wc*from,const wc*to){wc t[P];cat(t,to,L".new");if(!CopyFileW(from,t,0)){err(from);DeleteFileW(t);return 0;}SetFileAttributesW(t,0x80);if(!MoveFileExW(t,to,1)){err(to);DeleteFileW(t);return 0;}return 1;}
static int del(const wc*f){if(!is(f))return 1;return DeleteFileW(f)?1:err(f);}
/* 1 = this PhysXLoader.dll is ours: it writes FastMath.log and forwards to PhysXLoader_orig */
static int ours(const wc*f){static u8 b[1<<18];u32 n=0;H h=CreateFileW(f,0x80000000,7,0,3,0,0);if(h==(H)-1)return 0;ReadFile(h,b,sizeof b,&n,0);CloseHandle(h);static const char k[]="PhysXLoader_orig.";for(u32 i=0;i+17<=n;i++){int j=0;while(j<17&&b[i+j]==(u8)k[j])j++;if(j==17)return 1;}return 0;}
static u32 stamp(const wc*f){u32 n,o=0,s=0;H h=CreateFileW(f,0x80000000,7,0,3,0,0);if(h==(H)-1)return 0;SetFilePointer(h,60,0,0);ReadFile(h,&o,4,&n,0);SetFilePointer(h,o+8,0,0);ReadFile(h,&s,4,&n,0);CloseHandle(h);return s;}
static int check(int install){
  GF(ex,L"Gothic III Forsaken Gods.exe");GF(en,L"Engine.dll");GF(ga,L"Game.dll");
  if(!is(ex)||!is(en)){say(T(L"Тут немає Gothic 3 Forsaken Gods: ",L"Gothic 3 Forsaken Gods is not here: "),dir);return 0;}
  H h=CreateFileW(ex,0xC0000000,0,0,3,0,0);if(h==(H)-1){err(T(L"гра запущена (закрий її) або в папку не можна писати",L"the game is running (close it) or the folder is write-protected"));return 0;}CloseHandle(h);
  if(install&&(stamp(en)!=ENGINE_STAMP||stamp(ga)!=GAME_STAMP)){say(T(L"Інша версія гри. Потрібна Forsaken Gods Enhanced Edition 2.01 зі Steam.",L"Different game version. Forsaken Gods Enhanced Edition 2.01 from Steam is needed."),L"");return 0;}
  return 1;}
static int perf(int in){GF(p,L"PhysXLoader.dll");GF(o,L"PhysXLoader_orig.dll");GF(lg,L"FastMath.log");SF(n,L"performance\\PhysXLoader.dll");
  if(in){ if(!is(n))return err(n);
    if(!ours(p)){ if(!is(p))return err(p); if(!MoveFileExW(p,o,1))return err(p); if(!put(n,p)){MoveFileExW(o,p,1);return 0;} }   /* fresh, or Steam put its own file back */
    else { if(!is(o)){say(T(L"Немає PhysXLoader_orig.dll: перевір файли гри у Steam і повтори.",L"PhysXLoader_orig.dll is missing: verify the game files in Steam and try again."),L"");return 0;} if(!put(n,p))return 0; }
    say(T(L"Швидкодія: встановлено",L"Performance: installed"),L"");return 1; }
  if(ours(p)){ if(!is(o)){say(T(L"Немає PhysXLoader_orig.dll: перевір файли гри у Steam.",L"PhysXLoader_orig.dll is missing: verify the game files in Steam."),L"");return 0;} if(!MoveFileExW(o,p,1))return err(p); }
  else if(is(p)&&is(o)&&!del(o))return 0;
  del(lg);say(T(L"Швидкодія: видалено",L"Performance: removed"),L"");return 1;}
static int map(int in){GF(d,L"scripts");GF(l,L"scripts\\Script_Minimap.dll");GF(m,L"scripts\\Minimap.map");GF(i,L"scripts\\Minimap.ini");GF(g,L"scripts\\Minimap.log");SF(sl,L"minimap\\Script_Minimap.dll");SF(sm,L"minimap\\Minimap.map");SF(si,L"minimap\\Minimap.ini");
  if(in){CreateDirectoryW(d,0);if(!put(sm,m)||(!is(i)&&!put(si,i))||!put(sl,l))return 0;say(T(L"Мінікарта: встановлено",L"Minimap: installed"),L"");return 1;}
  if(!del(l)||!del(m)||!del(i)||!del(g))return 0;say(T(L"Мінікарта: видалено",L"Minimap: removed"),L"");return 1;}
/* a voice pack is kept on removal (renamed), since it may be the only copy */
static int voice(int in){GF(v,L"Data\\Speech_English.mod");GF(x,L"Data\\Speech_English.mod.off");SF(s,L"voice\\Speech_English.mod");
  if(in){if(!is(s))return err(s);if(is(v)&&!is(x)&&!MoveFileExW(v,x,0))return err(v);if(!put(s,v))return 0;say(T(L"Озвучка: встановлено (мова озвучки в грі: English)",L"Voices: installed (keep the voice language on English)"),L"");return 1;}
  if(is(v)&&!MoveFileExW(v,x,1))return err(v);say(T(L"Озвучка: вимкнено (файл лишився як Speech_English.mod.off)",L"Voices: off (kept as Speech_English.mod.off)"),L"");return 1;}
static int run(int in,int what){ll=0;logt[0]=0;int n=len(dir);if(n&&dir[n-1]!='\\'){dir[n]='\\';dir[n+1]=0;}if(!what){say(T(L"Нічого не вибрано.",L"Nothing selected."),L"");return 0;}if(!check(in))return 0;int ok=1;if(what&1)ok&=perf(in);if(what&2)ok&=map(in);if(what&4)ok&=voice(in);return ok;}
static int reg(H root,const wc*k,const wc*v,u32 view,wc*o){H h;u32 n=(P-60)*2,t=0;if(RegOpenKeyExW(root,k,0,0x20019|view,&h))return 0;long r=RegQueryValueExW(h,v,0,&t,o,&n);RegCloseKey(h);if(r||t!=1)return 0;o[n/2]=0;return o[0]!=0;}
static int game(void){wc e[P];cat(e,dir,L"\\Gothic III Forsaken Gods.exe");return is(e);}
static void find(void){static const wc k[]=L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Steam App 65600";
  cat(dir,src,L"");dir[len(dir)-1]=0;if(game())return;
  if(reg((H)0x80000002,k,L"InstallLocation",0x100,dir)&&game())return; if(reg((H)0x80000002,k,L"InstallLocation",0x200,dir)&&game())return;
  wc s[P];if(reg((H)0x80000001,L"Software\\Valve\\Steam",L"SteamPath",0,s)||reg((H)0x80000002,L"SOFTWARE\\Valve\\Steam",L"InstallPath",0x200,s)){for(wc*p=s;*p;p++)if(*p=='/')*p='\\';cat(dir,s,L"\\steamapps\\common\\Gothic 3 Forsaken Gods");if(game())return;}
  dir[0]=0;}
static H win,edit,box[3],out;
static H ctl(const wc*c,const wc*t,u32 st,int x,int y,int w,int h,int id){H r=CreateWindowExW(eq(c,L"EDIT")?0x200:0,c,t,0x50000000|st,x,y,w,h,win,(H)id,0,0);SendMessageW(r,0x30,(u32)GetStockObject(17),1);return r;}
static int A proc(H w,u32 m,u32 a,int b){
  if(m==2){PostQuitMessage(0);return 0;}
  if(m==0x111){int id=a&0xffff;
    if(id==10){struct{H o,r;wc*n;const wc*t;u32 f;void*c;int p,i;}bi={w,0,0,T(L"Папка Gothic 3 Forsaken Gods",L"Gothic 3 Forsaken Gods folder"),0x41,0,0,0};wc p[P];bi.n=p;H l=SHBrowseForFolderW(&bi);if(l){if(SHGetPathFromIDListW(l,p))SetWindowTextW(edit,p);CoTaskMemFree(l);}}
    if(id==11||id==12){int q=0;for(int i=0;i<3;i++)if(box[i]&&SendMessageW(box[i],0xf0,0,0)==1)q|=1<<i;GetWindowTextW(edit,dir,P-60);SetWindowTextW(out,T(L"Працюю…",L"Working…"));UpdateWindow(out);int ok=run(id==11,q);SetWindowTextW(out,logt);MessageBoxW(w,logt,ok?T(L"Готово",L"Done"):T(L"Не вийшло",L"Failed"),ok?0x40:0x30);}
    return 0;}
  return DefWindowProcW(w,m,a,b);}
static void gui(void){struct{u32 s;void*p;int c,e;H i,ic,cu,b;const wc*m,*n;}k={0,proc,0,0,GetModuleHandleW(0),0,LoadCursorW(0,(const wc*)32512),(H)16,0,L"G3Mods"};RegisterClassW(&k);CoInitialize(0);
  win=CreateWindowExW(0,L"G3Mods",T(L"Моди для Gothic 3 Forsaken Gods",L"Gothic 3 Forsaken Gods mods"),0x00CA0000,(GetSystemMetrics(0)-560)/2,(GetSystemMetrics(1)-330)/2,560,330,0,0,k.i,0);
  ctl(L"STATIC",T(L"Папка гри:",L"Game folder:"),0,16,14,300,18,0);edit=ctl(L"EDIT",dir,0x10080,16,34,410,24,9);ctl(L"BUTTON",T(L"Вибрати…",L"Browse…"),0x10000,434,33,100,26,10);
  box[0]=ctl(L"BUTTON",T(L"Швидкодія (потрібна на Mac із CrossOver)",L"Performance (made for Mac with CrossOver)"),0x10003,16,72,500,22,1);box[1]=ctl(L"BUTTON",T(L"Мінікарта, мапа світу й цілі завдань",L"Minimap, world map and quest goals"),0x10003,16,98,500,22,2);
  SF(v,L"voice\\Speech_English.mod");if(is(v))box[2]=ctl(L"BUTTON",T(L"Українська озвучка",L"Ukrainian voices"),0x10003,16,124,500,22,3);
  for(int i=0;i<3;i++)if(box[i])SendMessageW(box[i],0xf1,1,0);
  ctl(L"BUTTON",T(L"Встановити",L"Install"),0x10001,16,158,150,30,11);ctl(L"BUTTON",T(L"Видалити",L"Remove"),0x10000,176,158,150,30,12);
  out=ctl(L"EDIT",dir[0]?T(L"Гру знайдено. Перед встановленням закрий її.",L"Game found. Close it before installing."):T(L"Гру не знайдено, вибери папку.",L"Game not found, choose its folder."),0x844,16,200,518,80,13);
  struct{u8 b[64];}ms;ShowWindow(win,1);while(GetMessageW(&ms,0,0,0)>0)if(!IsDialogMessageW(win,&ms)){TranslateMessage(&ms);DispatchMessageW(&ms);}}
__attribute__((force_align_arg_pointer)) void start(void){uk=(GetUserDefaultUILanguage()&0x3ff)==0x22;int n=GetModuleFileNameW(0,src,P-1);while(n&&src[n-1]!='\\')n--;src[n]=0;cat(src,src,L"");{wc t[P];cat(t,src,L"files\\");memcpy(src,t,sizeof t);}
  int c,mode=0,q=0;const wc**v=CommandLineToArgvW(GetCommandLineW(),&c);find();
  for(int i=1;i<c;i++){if(eq(v[i],L"/install"))mode=1;else if(eq(v[i],L"/remove"))mode=2;else if(eq(v[i],L"perf"))q|=1;else if(eq(v[i],L"map"))q|=2;else if(eq(v[i],L"voice"))q|=4;else if(eq(v[i],L"/dir")&&i+1<c&&len(v[i+1])<P-60)cat(dir,v[++i],L"");}
  if(!mode){gui();ExitProcess(0);}
  int ok=run(mode==1,q);GF(lf,L"Gothic3Mods.log");static char b[12288];u32 k=WideCharToMultiByte(65001,0,logt,-1,b,sizeof b,0,0);H h=CreateFileW(lf,0x40000000,1,0,2,0,0);if(h!=(H)-1){WriteFile(h,b,k-1,&k,0);CloseHandle(h);}ExitProcess(!ok);}
