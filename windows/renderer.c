#ifdef _WIN32
#include "renderer.h"
#include "platform.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RW 36
#define RH 24
#define MW 30
#define MH 18
#define MAX_POINTS 9000

typedef struct { float x,y,z,nx,ny,nz; int color; } point3;
static point3 cloud[MAX_POINTS];
static int cloud_count;
static float zbuf[RH][RW], lightbuf[RH][RW];
static int colorbuf[RH][RW];
static volatile LONG stop_requested;

static BOOL WINAPI renderer_control_handler(DWORD control_type) {
    if (control_type == CTRL_C_EVENT || control_type == CTRL_BREAK_EVENT ||
        control_type == CTRL_CLOSE_EVENT) {
        InterlockedExchange(&stop_requested, 1);
        return TRUE;
    }
    return FALSE;
}

static int pixel(int r, int c, const char *logo) {
    int top = r < 8;
    int y = top ? r : r - 10;

    /* Tux uses its full 18-row bitmap; Windows flags have a center gap. */
    if (r < 0 || r >= MH)
        return 0;

    if (logo && (_stricmp(logo, "linux") == 0 ||
                 _stricmp(logo, "tux") == 0)) {
        static const char *tux[18] = {
            "........####........",
            "......########......",
            ".....##########.....",
            "....####....####....",
            "...####......####...",
            "..####...##...####..",
            "..###...####...###..",
            ".####...####...####.",
            ".####...####...####.",
            "..###....##....###..",
            "...####......####...",
            "....############....",
            ".....##########.....",
            "....############....",
            "...##############...",
            "..####........####..",
            ".####..........####.",
            "#####..........#####"
        };
        return c >= 5 && c < 25 && tux[r][c - 5] == '#';
    }

    if (y < 0 || y >= 8)
        return 0;

    if (logo && (_stricmp(logo, "windows11") == 0 ||
                 _stricmp(logo, "win11") == 0)) {
        /* Four equal, square panes with straight edges. */
        return ((c >= 2 && c < 12) || (c >= 17 && c < 27));
    }

    if (logo && (_stricmp(logo, "windows10") == 0 ||
                 _stricmp(logo, "win10") == 0)) {
        /* Four perspective panes: each column leans consistently. */
        {
            int skew = y / 3;
            int left = top ? 0 + skew : 1 + skew;
            int right = top ? 16 + skew : 17 + skew;
            int width = 10;
            return ((c >= left && c < left + width) ||
                    (c >= right && c < right + width));
        }
    }

    /* Windows 7: four curved, flowing panes with a wave through the flag. */
    {
        float t = (float)y / 7.0f;
        int wave = (int)(2.0f * sinf(t * 3.14159265f) + 0.5f);
        int shift = top ? wave : 2 - wave;
        int left = 1 + shift;
        int right = 16 + shift;
        int width = top ? 11 - y / 3 : 11 + y / 4;
        if (width < 8) width = 8;
        return ((c >= left && c < left + width) ||
                (c >= right && c < right + width));
    }
}
static int logo_color(const char *logo,int r,int c) {
    int top = r < 8;
    if (logo && (_stricmp(logo, "linux") == 0 || _stricmp(logo, "tux") == 0)) {
        if (r <= 5 && c >= 11 && c <= 18) return 97;
        if (r >= 10 && r <= 14 && c >= 10 && c <= 19) return 97;
        if ((r == 8 || r == 9 || r == 15 || r == 16) && c >= 12 && c <= 17) return 93;
        return 90;
    }
    if (logo && (_stricmp(logo, "windows7") == 0 || _stricmp(logo, "win7") == 0)) {
        if (top) return c < 15 ? 91 : 92;
        return c < 15 ? 94 : 93;
    }
    /* Windows 10/11 use a lighter blue rather than the dark-blue ANSI shade. */
    if (logo && (_stricmp(logo, "windows10") == 0 ||
                 _stricmp(logo, "win10") == 0 ||
                 _stricmp(logo, "windows11") == 0 ||
                 _stricmp(logo, "win11") == 0))
        return 96;
    return 94;
}
static void point_add(float x,float y,float z,float nx,float ny,float nz,int color) {
    float n=sqrtf(nx*nx+ny*ny+nz*nz);
    if (cloud_count>=MAX_POINTS || n<0.0001f) return;
    cloud[cloud_count].x=x; cloud[cloud_count].y=y; cloud[cloud_count].z=z;
    cloud[cloud_count].nx=nx/n; cloud[cloud_count].ny=ny/n; cloud[cloud_count].nz=nz/n; cloud[cloud_count].color=color;
    cloud_count++;
}
static void model_build(float size,float depth,const char *logo) {
    int r,c,k;
    cloud_count=0;
    for(r=0;r<MH;r++) for(c=0;c<MW;c++) if(pixel(r,c,logo)) {
        float x=((float)c-13.0f)*0.085f*size, y=(8.5f-(float)r)*0.085f*size;
        point_add(x,y,-0.25f*depth,0,0,-1,logo_color(logo,r,c));
        point_add(x,y, 0.25f*depth,0,0, 1,logo_color(logo,r,c));
        for(k=1;k<6;k++) {
            float z=((float)k/6.0f-0.5f)*0.5f*depth;
            if(!pixel(r,c-1,logo)) point_add(x-0.04f,y,z,-1,0,0,logo_color(logo,r,c));
            if(!pixel(r,c+1,logo)) point_add(x+0.04f,y,z,1,0,0,logo_color(logo,r,c));
            if(!pixel(r-1,c,logo)) point_add(x,y+0.04f,z,0,1,0,logo_color(logo,r,c));
            if(!pixel(r+1,c,logo)) point_add(x,y-0.04f,z,0,-1,0,logo_color(logo,r,c));
        }
    }
}
static void frame_render(float a,float b,float c,char frame[RH][RW+1]) {
    static const char ramp[]=" .,:;irsXA253hMHGS#9B&@";
    int i,x,y;
    float ca=cosf(a),sa=sinf(a),cb=cosf(b),sb=sinf(b),cc=cosf(c),sc=sinf(c);
    const float lx=-0.35f,ly=0.55f,lz=-0.76f;
    float hx=lx,hy=ly,hz=lz-1.0f,hl=sqrtf(hx*hx+hy*hy+hz*hz);
    hx/=hl;hy/=hl;hz/=hl;
    memset(zbuf,0,sizeof(zbuf)); memset(lightbuf,0,sizeof(lightbuf)); memset(colorbuf,0,sizeof(colorbuf));
    for(y=0;y<RH;y++){memset(frame[y],' ',RW);frame[y][RW]='\0';}
    for(i=0;i<cloud_count;i++) {
        point3 *p=&cloud[i];
        float y1=p->y*ca-p->z*sa,z1=p->y*sa+p->z*ca;
        float x2=p->x*cb+z1*sb,z2=-p->x*sb+z1*cb;
        float x3=x2*cc-y1*sc,y3=x2*sc+y1*cc,zc=z2+3.0f;
        float ny1=p->ny*ca-p->nz*sa,nz1=p->ny*sa+p->nz*ca;
        float nx2=p->nx*cb+nz1*sb,nz2=-p->nx*sb+nz1*cb;
        float nx3=nx2*cc-ny1*sc,ny3=nx2*sc+ny1*cc;
        float inv,diff,specdot,spec,lum;
        int sx,sy;
        if(zc<0.15f) continue;
        inv=1.0f/zc;sx=(int)(RW*0.5f+36.0f*x3*inv);sy=(int)(RH*0.5f-13.0f*y3*inv);
        if(sx<0||sx>=RW||sy<0||sy>=RH||inv<=zbuf[sy][sx]) continue;
        diff=nx3*lx+ny3*ly+nz2*lz;if(diff<0)diff=0;
        specdot=nx3*hx+ny3*hy+nz2*hz;if(specdot<0)specdot=0;
        spec=specdot*specdot;spec=spec*spec*spec*spec;
        lum=0.08f+0.62f*diff+0.30f*spec;if(lum>1)lum=1;
        zbuf[sy][sx]=inv;lightbuf[sy][sx]=lum;colorbuf[sy][sx]=p->color;
    }
    for(y=0;y<RH;y++) for(x=0;x<RW;x++) if(zbuf[y][x]>0) {
        int shade=(int)(lightbuf[y][x]*((int)sizeof(ramp)-2)+0.5f);
        if(shade<0)shade=0;if(shade>(int)sizeof(ramp)-2)shade=(int)sizeof(ramp)-2;
        frame[y][x]=ramp[shade];
    }
}
int fetch_win_render(const fetch_win_info_item *items,int count,int max_frames,double duration,int rotation_mask,float speed,float size,float depth,const char *logo) {
    char frame[RH][RW+1],out[30000];
    fetch_win_info_item live_items[FETCH_WIN_INFO_ITEMS];
    float a=-0.25f,b=0,c=0;
    int dragging=0,lastx=0,lasty=0;
    fetch_input_event ev;
    fetch_terminal_size term_size;
    int visible_rows=RH;
    unsigned long long frames=0;
    const char *test_value = getenv("FETCH_RENDER_TEST_FRAMES");
    int test_frames = test_value ? atoi(test_value) : 0;
    double start_time = 0.0, now_time = 0.0;
    if(test_frames>0) max_frames=test_frames;
    if(duration>0.0 && !fetch_win_monotonic_time(&start_time)) return 1;
    if(count>FETCH_WIN_INFO_ITEMS) count=FETCH_WIN_INFO_ITEMS;
    if(count>0) { memcpy(live_items,items,(size_t)count*sizeof(live_items[0])); items=live_items; }
    model_build(size,depth,logo);
    InterlockedExchange(&stop_requested, 0);
    SetConsoleCtrlHandler(renderer_control_handler, TRUE);
    if(fetch_win_get_terminal_size(&term_size) && term_size.rows > 1 && term_size.rows <= RH + 1)
        visible_rows=term_size.rows-1;
    fetch_win_input_start();fetch_win_enable_ansi_if_supported();
    fetch_win_write_stdout("\033[?25l",6);
    for(;;) {
        if(InterlockedCompareExchange(&stop_requested, 0, 0)) goto finished;
        if(duration>0.0 && (!fetch_win_monotonic_time(&now_time) || now_time-start_time>=duration))
            goto finished;
        if(count>0 && frames>0 && frames%20ULL==0) {
            int refreshed=fetch_win_collect_system_info(live_items,FETCH_WIN_INFO_ITEMS);
            if(refreshed>0) count=refreshed;
        }
        while(fetch_win_poll_input(&ev)) {
            if(ev.type==4&&ev.key_down) goto finished;
            if(ev.type==5 && fetch_win_get_terminal_size(&term_size) && term_size.rows > 1)
                visible_rows=term_size.rows-1;
            if(visible_rows>RH) visible_rows=RH;
            if(ev.type==2&&ev.button==1){dragging=ev.button_down;lastx=ev.x;lasty=ev.y;}
            else if(ev.type==1&&dragging){b+=(float)(ev.x-lastx)*0.025f;a+=(float)(ev.y-lasty)*0.025f;lastx=ev.x;lasty=ev.y;}
            else if(ev.type==3)b+=ev.wheel_delta>0?0.08f:-0.08f;
        }
        frame_render(a,b,c,frame);
        {
            int pos=snprintf(out,sizeof(out),"\033[H\033[1;36mAerofyl Fetch\033[0m  \033[1;37mWindows system\033[0m\n");
            int r;
            for(r=0;r<visible_rows&&pos<(int)sizeof(out)-1200;r++) {
                int x=0;
                while(x<RW && pos<(int)sizeof(out)-1200) {
                    int color=colorbuf[r][x] ? colorbuf[r][x] : 90;
                    int run=x;
                    int n=snprintf(out+pos,sizeof(out)-(size_t)pos,"\\033[%dm",color);
                    if(n<0 || pos+n >= (int)sizeof(out)-1200) break;
                    pos+=n;
                    while(x<RW && (colorbuf[r][x] ? colorbuf[r][x] : 90)==color &&
                          pos<(int)sizeof(out)-1200) out[pos++]=frame[r][x++];
                }
                if(r<count) {
                    int n=snprintf(out+pos,sizeof(out)-(size_t)pos,"\\033[0m   \\033[1;36m%-16s\\033[0m %.24s",items[r].label,items[r].value);
                    if(n<0 || pos+n >= (int)sizeof(out)-1200) break;
                    pos+=n;
                }
                {
                    int n=snprintf(out+pos,sizeof(out)-(size_t)pos,"\\033[0m%s",r+1<visible_rows?"\\033[K\\n":"\\033[K");
                    if(n<0 || pos+n >= (int)sizeof(out)-1200) break;
                    pos+=n;
                }
            }
            fetch_win_write_stdout(out,(size_t)pos);
        }
        if(!dragging){if(rotation_mask&1)a+=0.018f*speed;if(rotation_mask&2)b+=0.027f*speed;if(rotation_mask&4)c+=0.009f*speed;}
        fetch_win_sleep_ms(50);
        frames++;
        if(max_frames>0 && frames >= (unsigned long long)max_frames) goto finished;
        if(frames>100000000ULL)frames=0;
    }
finished:
    SetConsoleCtrlHandler(renderer_control_handler, FALSE);
    fetch_win_input_stop();
    fetch_win_write_stdout("\033[0m\033[?25h\n",11);
    return 0;
}
#endif
