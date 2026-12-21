
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <sstream>
#include <shlwapi.h>

using namespace Gdiplus;

static std::wstring text=L"Make me ",file,deviceStatus;
static std::wstring adbDir;
static bool adbReady=false;
static bool caret=true;
static int mode=0,conn=0,tc_=0,gen=0;
static const wchar_t* MODES[]={L"Auto",L"Fast",L"Quality"};
static float S=1;
static std::wstring sent;
static int spin=0;
static int menu=0,mh=0,pick=-1;
static const wchar_t* TG[]={L"Studio",L"Game",L"Server"};
static int hot=0;

const int W=760,H=194;

struct Btn { float x,w; };
static Btn B[4]={{26,148},{204,162},{382,182},{584,150}};

static PrivateFontCollection* PF;

// IMPORTANT: Draw must be declared BEFORE CheckTablet.
static void Draw(HWND h);

static Image* Png(const wchar_t* n) {
    static std::map<std::wstring,Image*> c;
    Image*& im=c[n];

    if(!im) {
        HRSRC r=FindResourceW(0,n,(LPCWSTR)RT_RCDATA);
        if(!r) return 0;

        HGLOBAL hg=LoadResource(0,r);
        if(!hg) return 0;

        void* d=LockResource(hg);
        if(!d) return 0;

        IStream* stream=SHCreateMemStream(
            (const BYTE*)d,
            SizeofResource(0,r)
        );

        if(stream) {
            im=Image::FromStream(stream);
            stream->Release();
        }
    }

    return im;
}

static void Put(Graphics& g,const wchar_t* n,int x,int y) {
    Image* im=Png(n);
    if(im && im->GetLastStatus()==Ok) {
        g.DrawImage(im,Rect(x,y,im->GetWidth(),im->GetHeight()));
    }
}

static bool ExtractResFile(const wchar_t* name,const wchar_t* filename) {
    HRSRC r=FindResourceW(0,name,(LPCWSTR)RT_RCDATA);
    if(!r) return false;

    HGLOBAL hg=LoadResource(0,r);
    if(!hg) return false;

    void* data=LockResource(hg);
    DWORD sz=SizeofResource(0,r);

    if(!data || !sz) return false;

    std::wstring path=adbDir+L"\\"+filename;
    std::ofstream f(path,std::ios::binary);

    if(!f) return false;

    f.write((const char*)data,sz);
    return f.good();
}

static bool PrepareAdb() {
    if(adbReady) return true;

    wchar_t temp[MAX_PATH]={};
    if(!GetTempPathW(MAX_PATH,temp)) return false;

    adbDir=temp;
    adbDir+=L"PromptBox";
    CreateDirectoryW(adbDir.c_str(),0);

    bool ok=
        ExtractResFile(L"ADBEXE",L"adb.exe") &&
        ExtractResFile(L"ADBAPI",L"AdbWinApi.dll") &&
        ExtractResFile(L"ADBUSB",L"AdbWinUsbApi.dll");

    adbReady=ok;
    return ok;
}

static std::string ReadAdbDevices() {
    if(!PrepareAdb()) return "ERROR";

    SECURITY_ATTRIBUTES sa={sizeof(sa),0,TRUE};
    HANDLE rd=0,wr=0;

    if(!CreatePipe(&rd,&wr,&sa,0)) return "ERROR";

    SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0);

    std::wstring cmd=L"\""+adbDir+L"\\adb.exe\" devices -l";

    STARTUPINFOW si={sizeof(si)};
    si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    si.wShowWindow=SW_HIDE;
    si.hStdOutput=wr;
    si.hStdError=wr;
    si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi={};

    BOOL made=CreateProcessW(
        0,&cmd[0],0,0,TRUE,
        CREATE_NO_WINDOW,0,
        adbDir.c_str(),&si,&pi
    );

    CloseHandle(wr);

    if(!made) {
        CloseHandle(rd);
        return "ERROR";
    }

    WaitForSingleObject(pi.hProcess,5000);

    char buf[4096];
    DWORD got=0;
    std::string out;

    while(ReadFile(rd,buf,sizeof(buf),&got,0)&&got) {
        out.append(buf,got);
    }

    CloseHandle(rd);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return out;
}

static void CheckTablet(HWND h) {
    std::string out=ReadAdbDevices();

    if(out=="ERROR") {
        deviceStatus=L"USB tools could not start";
    }
    else if(out.find("unauthorized")!=std::string::npos) {
        deviceStatus=L"Tablet found - approve USB debugging on tablet";
        conn=1;
    }
    else if(out.find("\tdevice")!=std::string::npos) {
        deviceStatus=L"Lenovo tablet connected";
        conn=2;
    }
    else {
        deviceStatus=L"No ADB tablet yet - enable USB debugging";
        conn=0;
    }

    Draw(h);
}

static void Draw(HWND h) {
    RECT rc;
    GetWindowRect(h,&rc);

    int w=rc.right-rc.left;
    int ht=rc.bottom-rc.top;

    BITMAPINFO bi={
        {sizeof(BITMAPINFOHEADER),w,-ht,1,32,BI_RGB}
    };

    void* bits;
    HDC scr=GetDC(0);
    HDC mem=CreateCompatibleDC(scr);

    HBITMAP hb=CreateDIBSection(
        scr,&bi,DIB_RGB_COLORS,&bits,0,0
    );

    HGDIOBJ old=SelectObject(mem,hb);

    {
        Bitmap bmp(w,ht,w*4,PixelFormat32bppPARGB,(BYTE*)bits);
        Graphics g(&bmp);

        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        g.ScaleTransform(S,S);

        Put(g,L"BASE",0,0);

        const wchar_t* md[]={L"MODE0",L"MODE1",L"MODE2"};
        const wchar_t* cn[]={L"CONN0",L"CONN1",L"CONN2"};
        const wchar_t* nm[]={L"ATTACH",md[mode],cn[conn],L"CREATE"};

        for(int k=0;k<4;k++) {
            Put(g,nm[k],int(B[k].x)-12,102);

            if(hot==k+1) {
                GraphicsPath p;
                float x=B[k].x,bw=B[k].w;

                p.AddArc(x,114.f,60.f,60.f,90,180);
                p.AddArc(x+bw-60,114.f,60.f,60.f,270,180);
                p.CloseFigure();

                SolidBrush hl(Color(22,255,255,255));
                g.FillPath(&hl,&p);
            }
        }

        FontFamily f;
        int got=0;
        PF->GetFamilies(1,&f,&got);

        Font ft(&f,28,FontStyleRegular,UnitPixel);
        Font sm(&f,17,FontStyleRegular,UnitPixel);

        SolidBrush white(Color(238,242,250));

        StringFormat fmt(StringFormat::GenericTypographic());
        fmt.SetFormatFlags(
            fmt.GetFormatFlags()|
            StringFormatFlagsMeasureTrailingSpaces|
            StringFormatFlagsNoWrap
        );

        RectF m;
        g.MeasureString(
            text.c_str(),-1,&ft,PointF(0,0),&fmt,&m
        );

        float area=W-84;
        float off=m.Width>area?m.Width-area:0;

        g.SetClip(RectF(36,16,area+12,54));
        g.DrawString(
            text.c_str(),-1,&ft,
            PointF(42-off,26),&fmt,&white
        );

        if(caret&&GetFocus()==h) {
            Pen c(Color(238,242,250),2);
            float cx=45-off+(text.empty()?0:m.Width);
            g.DrawLine(&c,cx,26.f,cx,60.f);
        }

        g.ResetClip();

        if(gen) {
            SolidBrush cv(Color(12,86,188));
            g.FillEllipse(&cv,681,127,35,35);

            Pen sp(Color(238,242,250),3.5f);
            g.DrawArc(&sp,687.f,133.f,22.f,22.f,float(gen*60%360),260.f);
        }

        if(!file.empty()) {
            std::wstring n=
                (file.size()>40?file.substr(0,37)+L"...":file)+L"  \x00D7";

            g.DrawString(n.c_str(),-1,&sm,PointF(44,78),&white);
        }

        if(menu) {
            float x=B[menu-1].x;
            GraphicsPath p;
            float y=180,w2=210,hh=150,r=36;

            p.AddArc(x,y,r,r,180,90);
            p.AddArc(x+w2-r,y,r,r,270,90);
            p.AddArc(x+w2-r,y+hh-r,r,r,0,90);
            p.AddArc(x,y+hh-r,r,r,90,90);
            p.CloseFigure();

            SolidBrush fill(Color(252,18,25,39));
            g.FillPath(&fill,&p);

            Pen edge(Color(70,84,110),1.5f);
            g.DrawPath(&edge,&p);

            for(int k=0;k<3;k++) {
                float iy=y+9+k*44;

                if(pick==k) {
                    SolidBrush hl(Color(24,255,255,255));
                    g.FillRectangle(&hl,x+8,iy,w2-16,44.f);
                }

                g.DrawString(
                    menu==2?MODES[k]:TG[k],
                    -1,&sm,PointF(x+22,iy+10),&white
                );

                if(menu==2?mode==k:(conn&&tc_==k)) {
                    SolidBrush d(Color(60,140,255));
                    g.FillEllipse(&d,x+w2-34,iy+17,10.f,10.f);
                }
            }
        }

        if((!sent.empty()||!deviceStatus.empty())&&!menu) {
            GraphicsPath p;
            float x=40,y=182,w2=682,hh=92,r=40;

            p.AddArc(x,y,r,r,180,90);
            p.AddArc(x+w2-r,y,r,r,270,90);
            p.AddArc(x+w2-r,y+hh-r,r,r,0,90);
            p.AddArc(x,y+hh-r,r,r,90,90);
            p.CloseFigure();

            SolidBrush fill(Color(252,18,25,39));
            g.FillPath(&fill,&p);

            Pen edge(Color(70,84,110),1.5f);
            g.DrawPath(&edge,&p);

            const std::wstring& line=sent.empty()?deviceStatus:sent;
            g.DrawString(line.c_str(),-1,&sm,PointF(x+24,y+18),&white);

            SolidBrush dim(Color(150,163,188));

            const wchar_t* sub=sent.empty()
                ?L"Connect with a data USB cable; ADB authorization is required"
                :L"Generating\x2026";

            g.DrawString(sub,-1,&sm,PointF(x+54,y+52),&dim);

            if(!sent.empty()) {
                Pen sp(Color(60,140,255),3.f);
                g.DrawArc(&sp,x+25,y+53,18.f,18.f,float(spin*24%360),260.f);
            }
        }
    }

    POINT src={0,0};
    SIZE sz={w,ht};
    BLENDFUNCTION bl={AC_SRC_OVER,0,255,AC_SRC_ALPHA};

    UpdateLayeredWindow(h,scr,0,&sz,mem,&src,0,&bl,ULW_ALPHA);

    SelectObject(mem,old);
    DeleteObject(hb);
    DeleteDC(mem);
    ReleaseDC(0,scr);
}

static void Go(HWND h) {
    menu=0;

    if(!text.empty()) {
        sent=text.size()>48?text.substr(0,45)+L"...":text;
        text.clear();
        spin=0;
        gen=1;
        SetTimer(h,3,40,0);
    }
    else {
        sent.clear();
        KillTimer(h,3);
        gen=0;
    }

    Draw(h);
}

static int Item(LPARAM l) {
    if(!menu) return -1;

    float x=GET_X_LPARAM(l)/S-B[menu-1].x;
    float y=GET_Y_LPARAM(l)/S-189;

    if(x<0||x>210||y<0||y>=132) return -1;

    return int(y/44);
}

static int Hit(LPARAM l) {
    float x=GET_X_LPARAM(l)/S;
    float y=GET_Y_LPARAM(l)/S;

    if(y<114||y>174) return 0;

    for(int i=0;i<4;i++) {
        if(x>=B[i].x&&x<=B[i].x+B[i].w) return i+1;
    }

    return 0;
}

static int Menu(HWND h,int i,const wchar_t*const*items,int n) {
    HMENU m=CreatePopupMenu();

    for(int k=0;k<n;k++) {
        AppendMenuW(m,MF_STRING,k+1,items[k]);
    }

    POINT p={int(B[i].x*S),int(178*S)};
    ClientToScreen(h,&p);
    SetForegroundWindow(h);

    int r=TrackPopupMenu(m,TPM_RETURNCMD,p.x,p.y,0,h,0);
    DestroyMenu(m);

    return r;
}

static void Click(HWND h,int n) {
    if(n==4) Go(h);

    if(n==1) menu=0;

    if(n==1) {
        wchar_t path[MAX_PATH]=L"";
        wchar_t name[MAX_PATH]=L"";

        OPENFILENAMEW o={sizeof(o)};
        o.hwndOwner=h;
        o.lpstrFile=path;
        o.nMaxFile=MAX_PATH;
        o.lpstrFileTitle=name;
        o.nMaxFileTitle=MAX_PATH;
        o.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;

        if(GetOpenFileNameW(&o)) file=name;
    }
    else if(n==2) {
        menu=menu==2?0:2;
    }
    else if(n==3) {
        menu=menu==3?0:3;
    }

    Draw(h);
}

static LRESULT CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l) {
    switch(m) {

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        Draw(h);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        if(w==3) {
            ++spin;
            if(gen&&spin>12) gen=0;
            Draw(h);
            return 0;
        }

        if(w==4) {
            CheckTablet(h);
            return 0;
        }

        if(w==1) {
            caret=!caret;
            Draw(h);
        }
        else if(IsWindowVisible(h)) {
            SetWindowPos(h,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        }

        return 0;

    case WM_CHAR:
        if(w==13) {
            Go(h);
        }
        else if(w==8) {
            if(!text.empty()) text.pop_back();
        }
        else if(w==127) {
            while(!text.empty()&&text.back()==L' ') text.pop_back();
            while(!text.empty()&&text.back()!=L' ') text.pop_back();
        }
        else if(w==22) {
            if(OpenClipboard(h)) {
                HANDLE d=GetClipboardData(CF_UNICODETEXT);

                if(d) {
                    const wchar_t* s=(const wchar_t*)GlobalLock(d);

                    for(;s&&*s&&text.size()<500;s++) {
                        if(*s>=32) text+=*s;
                    }

                    if(s) GlobalUnlock(d);
                }

                CloseClipboard();
            }
        }
        else if(w>=32&&text.size()<500) {
            text+=(wchar_t)w;
        }

        caret=true;
        Draw(h);
        return 0;

    case WM_MOUSEMOVE: {
        int it=Item(l);

        if(it!=pick) {
            pick=it;
            Draw(h);
        }

        int n=Hit(l);

        if(n!=hot) {
            hot=n;
            Draw(h);
        }

        TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,h,0};
        TrackMouseEvent(&t);
        return 0;
    }

    case WM_MOUSELEAVE:
        hot=0;
        Draw(h);
        return 0;

    case WM_LBUTTONDOWN: {
        SetForegroundWindow(h);
        SetFocus(h);

        int it=Item(l);

        if(it>=0) {
            if(menu==2) {
                mode=it;
            }
            else {
                tc_=it;
                conn=1;
                deviceStatus=L"Checking USB tablet...";
                CheckTablet(h);
                SetTimer(h,4,2500,0);
            }

            menu=0;
            Draw(h);
            return 0;
        }

        int n=Hit(l);

        if(!n) menu=0;

        float x=GET_X_LPARAM(l)/S;
        float y=GET_Y_LPARAM(l)/S;

        if(n) {
            Click(h,n);
        }
        else if(!file.empty()&&y>=72&&y<=102&&x>=40&&x<=70+file.size()*10) {
            file.clear();
        }
        else {
            ReleaseCapture();
            SendMessage(h,WM_NCLBUTTONDOWN,HTCAPTION,0);
        }

        Draw(h);
        return 0;
    }

    case WM_HOTKEY:
        if(w==1) DestroyWindow(h);
        else ShowWindow(h,IsWindowVisible(h)?SW_HIDE:SW_SHOW);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(h,m,w,l);
}

int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,PWSTR,int) {
    SetProcessDPIAware();

    ULONG_PTR tk;
    GdiplusStartupInput in;
    GdiplusStartup(&tk,&in,0);

    HDC d=GetDC(0);
    S=GetDeviceCaps(d,LOGPIXELSX)/96.f*0.5f;
    ReleaseDC(0,d);

    WNDCLASSW c={};
    c.lpfnWndProc=Proc;
    c.hInstance=hi;
    c.lpszClassName=L"PromptBoxWnd";
    c.hCursor=LoadCursor(0,IDC_ARROW);
    RegisterClassW(&c);

    int w=int(W*S);
    int h=int((H+145)*S);

    HWND win=CreateWindowExW(
        WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED,
        c.lpszClassName,L"Prompt Box",WS_POPUP,
        (GetSystemMetrics(SM_CXSCREEN)-w)/2,
        (GetSystemMetrics(SM_CYSCREEN)-int(H*S))/2,
        w,h,0,0,hi,0
    );

    PF=new PrivateFontCollection;

    {
        HRSRC r=FindResourceW(0,L"TTF",(LPCWSTR)RT_RCDATA);

        if(r) {
            HGLOBAL hg=LoadResource(0,r);

            if(hg) {
                PF->AddMemoryFont(
                    LockResource(hg),
                    SizeofResource(0,r)
                );
            }
        }
    }

    Draw(win);

    ShowWindow(win,SW_SHOW);
    SetForegroundWindow(win);

    RegisterHotKey(win,1,MOD_CONTROL|MOD_SHIFT,'Q');
    RegisterHotKey(win,2,MOD_CONTROL|MOD_SHIFT,'H');

    SetTimer(win,1,500,0);
    SetTimer(win,2,200,0);

    MSG msg;

    while(GetMessageW(&msg,0,0,0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    GdiplusShutdown(tk);
    return 0;
}
