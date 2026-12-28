// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include <string.h>
#include "os_api.h"
#define NK_INCLUDE_FIXED_TYPES
#define NK_IMPLEMENTATION
#define NK_MEMCPY memcpy
#define NK_MEMSET memset
#include "nuklear.h"

static float measure(nk_handle h,float height,const char *s,int len) { return 8*len; }
static int rgb(struct nk_color c) { return c.r<<16 | c.g<<8 | c.b; }

typedef struct { int *words,used,capacity,x,y; } List;
static void emit(List *l,int op,struct nk_color color,int x,int y,int w,int h,const char *text) {
    if (!color.a || l->used<0) return;
    int size=6+(text?w:0);
    if (size>l->capacity-l->used) { l->used=-1; return; }
    int *p=l->words+l->used;
    l->used+=size;
    p[0]=op; p[1]=rgb(color); p[2]=x+l->x; p[3]=y+l->y; p[4]=w; p[5]=h;
    if (text) for (int i=0;i<w;i++) p[i+6]=(unsigned char)text[i];
}

// A single scratch arena per VM. No pixels are allocated for a component.
int nkWidget(int *words,int capacity,int x,int y,int w,int h,int kind,int value,const char *label) {
    static struct nk_context ctx;
    static union { uint64_t align; char data[32768]; } arena;
    static const struct nk_user_font font={.height=16,.width=measure};
    if (w<1 || h<1 || w>8192 || h>8192 || x<-8192 || x>8192 || y<-8192 || y>8192) return 0;
    if (!nk_init_fixed(&ctx,arena.data,sizeof arena,&font)) return -1;
    ctx.style.window.padding=nk_vec2(0,0);
    ctx.style.window.spacing=nk_vec2(0,0);
    ctx.style.window.min_size=nk_vec2(1,1);
    ctx.style.window.fixed_background=nk_style_item_color(nk_rgba(0,0,0,0));
    ctx.style.text.color=nk_rgb(0,0,0);
    ctx.style.checkbox.text_normal=nk_rgb(0,0,0);
    ctx.style.button.rounding=0;
    nk_input_begin(&ctx);
    nk_input_motion(&ctx,-1,-1);
    nk_input_end(&ctx);
    if (nk_begin(&ctx,"widget",nk_rect(0,0,w,h),NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_NO_INPUT)) {
        nk_layout_row_dynamic(&ctx,h,1);
        switch(kind) {
        case 1:
            if (value) ctx.style.button.normal=ctx.style.button.active;
            nk_button_label(&ctx,label);
            break;
        case 2: {
            nk_bool checked=value!=0;
            nk_checkbox_label(&ctx,label,&checked);
            break;
        }
        case 3: {
            nk_size n=value<0?0:value>100?100:value;
            nk_progress(&ctx,&n,100,NK_FIXED);
            break;
        }
        default: nk_label(&ctx,label,NK_TEXT_LEFT); break;
        }
    }
    nk_end(&ctx);
    List list={words,0,capacity,x,y};
    const struct nk_command *cmd;
    nk_foreach(cmd,&ctx) {
        if (cmd->type==NK_COMMAND_RECT_FILLED) {
            const struct nk_command_rect_filled *r=(const void *)cmd;
            emit(&list,OS_FILL,r->color,r->x,r->y,r->w,r->h,NULL);
        } else if (cmd->type==NK_COMMAND_RECT) {
            const struct nk_command_rect *r=(const void *)cmd;
            emit(&list,OS_FILL,r->color,r->x,r->y,r->w,1,NULL);
            emit(&list,OS_FILL,r->color,r->x,r->y+r->h-1,r->w,1,NULL);
            emit(&list,OS_FILL,r->color,r->x,r->y,1,r->h,NULL);
            emit(&list,OS_FILL,r->color,r->x+r->w-1,r->y,1,r->h,NULL);
        } else if (cmd->type==NK_COMMAND_TEXT) {
            const struct nk_command_text *t=(const void *)cmd;
            int n=t->length;
            if (t->x+8*n>w) n=(w-t->x)/8;
            if (n>0) emit(&list,OS_TEXT,t->foreground,t->x,t->y,n,0,t->string);
        }
    }
    nk_free(&ctx);
    return list.used;
}
