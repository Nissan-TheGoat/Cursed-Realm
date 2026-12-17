#include <pspuser.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspge.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Cursed Realm 3D", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define BUF_WIDTH 512
#define SCR_WIDTH 480
#define SCR_HEIGHT 272
#define PI 3.14159265f

static unsigned int __attribute__((aligned(16))) list[262144];
static unsigned short __attribute__((aligned(16))) depth[BUF_WIDTH * SCR_HEIGHT];

typedef struct { unsigned int color; float x,y,z; } Vertex;
static int running = 1;

static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;running=0;return 0;}
static int cb_thread(SceSize a,void*b){
    (void)a;(void)b;
    int id=sceKernelCreateCallback("Exit",exit_cb,0);
    if(id>=0)sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();return 0;
}
static void setup_callbacks(void){
    int id=sceKernelCreateThread("cb_thread",cb_thread,0x11,0xFA0,0,0);
    if(id>=0)sceKernelStartThread(id,0,0);
}

static const Vertex cube[] = {
    {0, -0.5f,-0.5f, 0.5f},{0,0.5f,-0.5f,0.5f},{0,0.5f,0.5f,0.5f},
    {0,-0.5f,-0.5f,0.5f},{0,0.5f,0.5f,0.5f},{0,-0.5f,0.5f,0.5f},
    {0,0.5f,-0.5f,-0.5f},{0,-0.5f,-0.5f,-0.5f},{0,-0.5f,0.5f,-0.5f},
    {0,0.5f,-0.5f,-0.5f},{0,-0.5f,0.5f,-0.5f},{0,0.5f,0.5f,-0.5f},
    {0,-0.5f,-0.5f,-0.5f},{0,-0.5f,-0.5f,0.5f},{0,-0.5f,0.5f,0.5f},
    {0,-0.5f,-0.5f,-0.5f},{0,-0.5f,0.5f,0.5f},{0,-0.5f,0.5f,-0.5f},
    {0,0.5f,-0.5f,0.5f},{0,0.5f,-0.5f,-0.5f},{0,0.5f,0.5f,-0.5f},
    {0,0.5f,-0.5f,0.5f},{0,0.5f,0.5f,-0.5f},{0,0.5f,0.5f,0.5f},
    {0,-0.5f,0.5f,0.5f},{0,0.5f,0.5f,0.5f},{0,0.5f,0.5f,-0.5f},
    {0,-0.5f,0.5f,0.5f},{0,0.5f,0.5f,-0.5f},{0,-0.5f,0.5f,-0.5f},
    {0,-0.5f,-0.5f,-0.5f},{0,0.5f,-0.5f,-0.5f},{0,0.5f,-0.5f,0.5f},
    {0,-0.5f,-0.5f,-0.5f},{0,0.5f,-0.5f,0.5f},{0,-0.5f,-0.5f,0.5f}
};

static void draw_box(float x,float y,float z,float sx,float sy,float sz,
                     unsigned int color,float rx) {
    ScePspFVector3 pos={x,y,z};
    ScePspFVector3 scale={sx,sy,sz};
    ScePspFVector3 rot={0.0f,rx,0.0f};
    Vertex v[36];
    int i;
    for(i=0;i<36;i++){v[i]=cube[i];v[i].color=color;}
    sceGumPushMatrix();
    sceGumTranslate(&pos);
    sceGumRotateXYZ(&rot);
    sceGumScale(&scale);
    sceGumDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,
                    36,0,v);
    sceGumPopMatrix();
}

static void draw_person(float x,float z,int enemy,float phase) {
    unsigned int coat=enemy?0xff2525a8:0xff252525;
    unsigned int skin=enemy?0xff6b6bdb:0xffc9a77f;
    unsigned int hair=enemy?0xff181878:0xffeeeeee;
    float swing=sinf(phase)*0.12f;
    draw_box(x,0.92f,z,0.42f,0.78f,0.25f,coat,0);
    draw_box(x,1.53f,z,0.34f,0.34f,0.32f,skin,0);
    draw_box(x,1.72f,z-0.015f,0.38f,0.16f,0.36f,hair,0);
    draw_box(x-0.29f,0.94f,z,0.14f,0.66f,0.16f,coat,swing);
    draw_box(x+0.29f,0.94f,z,0.14f,0.66f,0.16f,coat,-swing);
    draw_box(x-0.12f,0.35f,z,0.17f,0.58f,0.19f,0xff303044,-swing);
    draw_box(x+0.12f,0.35f,z,0.17f,0.58f,0.19f,0xff303044,swing);
}

static void init_gu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT,list);
    sceGuDrawBuffer(GU_PSM_8888,(void*)0,BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH,SCR_HEIGHT,(void*)0x88000,BUF_WIDTH);
    sceGuDepthBuffer((void*)0x110000,BUF_WIDTH);
    sceGuOffset(2048-(SCR_WIDTH/2),2048-(SCR_HEIGHT/2));
    sceGuViewport(2048,2048,SCR_WIDTH,SCR_HEIGHT);
    sceGuDepthRange(65535,0);
    sceGuScissor(0,0,SCR_WIDTH,SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuShadeModel(GU_SMOOTH);
    sceGuFrontFace(GU_CW);
    sceGuEnable(GU_CULL_FACE);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

int main(void) {
    SceCtrlData pad;
    unsigned int old=0;
    float px=0.0f,pz=0.0f,angle=0.0f,phase=0.0f;
    float ex=2.5f,ez=-5.0f;
    int pulse=0,hit=0;
    setup_callbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    init_gu();

    while(running) {
        sceCtrlReadBufferPositive(&pad,1);
        unsigned int pressed=pad.Buttons & ~old;
        old=pad.Buttons;
        if(pad.Buttons & PSP_CTRL_LEFT) angle+=0.045f;
        if(pad.Buttons & PSP_CTRL_RIGHT) angle-=0.045f;
        float forward=pad.Ly<110 ? (110.0f-pad.Ly)/110.0f : 0.0f;
        float back=pad.Ly>145 ? (pad.Ly-145.0f)/110.0f : 0.0f;
        float strafe=(pad.Lx-128.0f)/128.0f;
        px+=sinf(angle)*(forward-back)*0.10f+cosf(angle)*strafe*0.045f;
        pz+=cosf(angle)*(forward-back)*0.10f-sinf(angle)*strafe*0.045f;
        if(pressed & PSP_CTRL_CROSS) {
            float dx=ex-px,dz=ez-pz;
            if(dx*dx+dz*dz<9.0f) hit=1;
            pulse=8;
        }
        if(hit){ex=3.0f;ez=-8.0f;hit=0;}
        {
            float dx=px-ex,dz=pz-ez;
            float d=sqrtf(dx*dx+dz*dz);
            if(d>1.5f){ex+=dx/d*0.012f;ez+=dz/d*0.012f;}
        }
        phase+=0.12f;
        sceGuStart(GU_DIRECT,list);
        sceGuClearColor(0xff12121b);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(55.0f,16.0f/9.0f,0.5f,100.0f);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        {
            ScePspFVector3 eye={px-sinf(angle)*5.0f,3.2f,pz-cosf(angle)*5.0f};
            ScePspFVector3 target={px,0.9f,pz};
            ScePspFVector3 up={0,1,0};
            sceGumLookAt(&eye,&target,&up);
        }
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();
        draw_box(0,-0.12f,0,30.0f,0.2f,30.0f,0xff34343c,0);
        {
            int n;
            for(n=-5;n<=5;n++){
                draw_box((float)n*2.5f,0.02f,-7.0f,0.035f,0.02f,25.0f,0xff55555e,0);
                draw_box(0.0f,0.02f,(float)n*2.5f,25.0f,0.02f,0.035f,0xff55555e,0);
            }
        }
        draw_box(-4.0f,1.0f,-7.0f,1.0f,2.0f,1.0f,0xff45455c,0);
        draw_box(4.0f,1.0f,-9.0f,1.0f,2.0f,1.0f,0xff45455c,0);
        draw_person(px,pz,0,phase);
        draw_person(ex,ez,1,phase+1.0f);
        if(pulse>0){
            draw_box(px,0.08f,pz,2.4f,0.04f,2.4f,0x6655aaff,0);
            pulse--;
        }
        sceGuFinish();
        sceGuSync(0,0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
        sceKernelDelayThread(16000);
    }
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
