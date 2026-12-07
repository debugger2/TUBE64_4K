#ifndef _HIRES_H_
#define _HIRES_H_
extern float HR_DepthK; //view distance multiplier (tunnel length and object depth), 1.0 = original game, set by "Depth Stretch" in tube.cpp config
#define HR_DEPTH_K HR_DepthK

#include <stdint.h>

//High resolution tunnel renderer (replaces the 320x200 omni_map lookup output with a
//bilinear-filtered, analytically generated tunnel at an arbitrary resolution).

#ifdef __cplusplus
extern "C" {
#endif

//Builds the per-pixel tunnel map for a full screen of (320*scale) x (200*scale) pixels. Returns the real size.
void HR_Setup(float scale,int *out_w,int *out_h);
void HR_Free(void);

//Renders one tunnel window into dst (ARGB8888, stride in pixels, full hires screen size).
//x0,y0,w,h  - window in low-res (320x200) coordinates
//sx,sy      - tunnel map offset in low-res pixels (tube_scroll_x/y)
//tex        - 256x256 8-bit tunnel texture, scroll - texture scroll (lo byte: angle, hi byte: depth)
//pal32      - 256 entries ARGB palette
void HR_RenderTunnel(uint32_t *dst,int dst_stride,int x0,int y0,int w,int h,int sx,int sy,const uint8_t *tex,uint16_t scroll,const uint32_t *pal32);


//Triangle of a 3D model (ships, enemies, obstacles), already projected into hires pixel coordinates.
typedef struct
{
 float x[3],y[3];       //hires screen coordinates
 float u[3],v[3];       //texel coordinates (0..255)
 float sh[3];           //shade level per vertex: 0..32 darkens (32 = unchanged), 33..63 brightens
 int type;              //0 flat, 1 gouraud (flat colour + shade), 2 textured, 3 textured + shade
 int gh;                //1 - 33% transparent blend
 int key;               //1 - texel 0 is transparent
 int colour;            //palette index for flat/gouraud
 const uint8_t *tex;    //256x256 texture for textured types
 int cx0,cy0,cx1,cy1;   //clip rectangle in hires pixels (cx1,cy1 exclusive)
} HRTri;

//layer=0: dst is an opaque ARGB image; layer=1: dst is a premultiplied ARGB layer (used for supersampled models)
void HR_DrawTri(uint32_t *dst,int dst_stride,const HRTri *t,const uint32_t *pal32,int layer);

//Box-filters a premultiplied layer drawn at ss times the resolution and composites it over the opaque image dst.
void HR_CompositeLayer(uint32_t *dst,int dst_stride,const uint32_t *layer,int layer_stride,int ss,int x0,int y0,int x1,int y1);

#ifdef __cplusplus
}
#endif

#endif
