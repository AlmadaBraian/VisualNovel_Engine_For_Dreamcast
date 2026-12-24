#include <png.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sprite.h"

// --- Configuración del atlas ---
#define FONT_IMG_W 512
#define FONT_IMG_H 372
#define FONT_CHAR_W 16   // ancho fijo en tu atlas, ajustar si tu script usa otro
#define FONT_CHAR_H 16   // alto de cada carácter


// --- Crear textura negra semi-transparente 2x2 ---
pvr_ptr_t create_black_texture(uint32 *w, uint32 *h)
{
    *w = 2; *h = 2;
    pvr_ptr_t tex = pvr_mem_malloc(2 * (*w) * (*h));
    if(!tex) return NULL;
    uint16 *ptr = (uint16*)tex;
    for(int i=0;i<(*w)*(*h);i++) ptr[i] = 0x8000; // negro semi-transparente ARGB4444
    return tex;
}

// --- Cargar PNG a textura PVR ---

/* Cargar PNG mediante libpng estándar y convertir a ARGB4444. */
pvr_ptr_t load_png_texture(
    const char *filename,
    uint32 *w,
    uint32 *h,
    uint32 *tex_w,
    uint32 *tex_h)
{
    png_image image;
    uint8_t *rgba = NULL;
    uint16_t *pixels = NULL;
    pvr_ptr_t tex = NULL;

    uint32 img_w, img_h;
    uint32 tw, th;
    size_t texture_size;

    if (!filename || !w || !h || !tex_w || !tex_h)
        return NULL;

    memset(&image, 0, sizeof(image));
    image.version = PNG_IMAGE_VERSION;

    /* Leer cabecera PNG. */
    if (!png_image_begin_read_from_file(&image, filename)) {
        printf("Error abriendo PNG %s: %s\n",
               filename, image.message);
        goto cleanup;
    }

    img_w = image.width;
    img_h = image.height;

    /* Limites de dimensiones de textura de la PVR. */
    if (img_w == 0 || img_h == 0 ||
        img_w > 1024 || img_h > 1024) {
        printf("Dimensiones PNG no admitidas: %lu x %lu\n",
               (unsigned long)img_w,
               (unsigned long)img_h);
        goto cleanup;
    }

    /* Decodificar siempre como RGBA de 8 bits por canal. */
    image.format = PNG_FORMAT_RGBA;

    rgba = malloc(PNG_IMAGE_SIZE(image));

    if (!rgba) {
        printf("Sin memoria RAM para PNG: %s\n", filename);
        goto cleanup;
    }

    if (!png_image_finish_read(&image, NULL, rgba, 0, NULL)) {
        printf("Error decodificando PNG %s: %s\n",
               filename, image.message);
        goto cleanup;
    }

    /* Ajustar dimensiones a potencias de dos. */
    tw = next_pow2(img_w);
    th = next_pow2(img_h);

    /* Dimension minima admitida por la PVR. */
    if (tw < 8) tw = 8;
    if (th < 8) th = 8;

    texture_size = (size_t)tw * th * sizeof(uint16_t);

    /* Crear textura en RAM con relleno transparente. */
    pixels = calloc((size_t)tw * th, sizeof(uint16_t));

    if (!pixels) {
        printf("Sin memoria para convertir PNG: %s\n",
               filename);
        goto cleanup;
    }

    /* Convertir RGBA8888 a ARGB4444. */
    for (uint32 y = 0; y < img_h; y++) {
        for (uint32 x = 0; x < img_w; x++) {

            size_t src = ((size_t)y * img_w + x) * 4;

            uint8_t r = rgba[src + 0];
            uint8_t g = rgba[src + 1];
            uint8_t b = rgba[src + 2];
            uint8_t a = rgba[src + 3];

            pixels[(size_t)y * tw + x] =
                (uint16_t)(
                    ((a >> 4) << 12) |
                    ((r >> 4) << 8)  |
                    ((g >> 4) << 4)  |
                    (b >> 4)
                );
        }
    }

    /* Liberar la imagen RGBA antes de reservar VRAM. */
    free(rgba);
    rgba = NULL;

    /* Reservar memoria de video. */
    tex = pvr_mem_malloc(texture_size);

    if (!tex) {
        printf("Sin memoria VRAM para PNG: %s\n", filename);
        goto cleanup;
    }

    /* Transferir textura lineal a la PVR. */
    pvr_txr_load(pixels, tex, texture_size);

    printf(
        "PNG OK: %s | Imagen: %lux%lu | "
        "Textura: %lux%lu | VRAM: %p\n",
        filename,
        (unsigned long)img_w,
        (unsigned long)img_h,
        (unsigned long)tw,
        (unsigned long)th,
        (void *)tex
    );

    /* Conservar dimensiones originales y de textura. */
    *w = img_w;
    *h = img_h;
    *tex_w = tw;
    *tex_h = th;

cleanup:

    free(rgba);
    free(pixels);
    png_image_free(&image);

    return tex;
}


void draw_sprite_anim(float x, float y, float draw_w, float draw_h,
                      int frame, int frames_per_row, uint32 tex_w, uint32 tex_h,
                      pvr_ptr_t tex, int row, int total_rows, float capa)
{
    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;
    pvr_vertex_t vert;

    // Si tu PNG tiene alpha, mantené ARGB4444; si no, usá RGB565.
    pvr_poly_cxt_txr(&cxt, PVR_LIST_TR_POLY, PVR_TXRFMT_ARGB4444 | PVR_TXRFMT_NONTWIDDLED,
                     tex_w, tex_h, tex, PVR_FILTER_BILINEAR);
    pvr_poly_compile(&hdr, &cxt);
    pvr_prim(&hdr, sizeof(hdr));

    // Cálculo correcto de UVs
    float frame_w = (float)tex_w / frames_per_row;
    float frame_h = (float)tex_h / total_rows;

    float u_per_frame = frame_w / tex_w;
    float v_per_row   = frame_h / tex_h;

    float u_start = frame * u_per_frame;
    float u_end   = u_start + u_per_frame;
    float v_start = row * v_per_row;
    float v_end   = v_start + v_per_row;

    vert.argb = 0xffffffff;
    vert.oargb = 0;
    vert.flags = PVR_CMD_VERTEX;

    vert.x = x;         vert.y = y;          vert.z = capa; vert.u = u_start; vert.v = v_start; pvr_prim(&vert, sizeof(vert));
    vert.x = x+draw_w;  vert.y = y;                        vert.u = u_end;   vert.v = v_start; pvr_prim(&vert, sizeof(vert));
    vert.x = x;         vert.y = y+draw_h;                 vert.u = u_start; vert.v = v_end;   pvr_prim(&vert, sizeof(vert));
    vert.flags = PVR_CMD_VERTEX_EOL;
    vert.x = x+draw_w;  vert.y = y+draw_h;                 vert.u = u_end;   vert.v = v_end;   pvr_prim(&vert, sizeof(vert));
}

// --- Colisiones AABB ---
int aabb_overlap(float x1, float y1, float w1, float h1,
                 float x2, float y2, float w2, float h2) {
    if (x1 + w1 <= x2) return 0;
    if (x1 >= x2 + w2) return 0;
    if (y1 + h1 <= y2) return 0;
    if (y1 >= y2 + h2) return 0;
    return 1;
}

// --- Dibujar sprite rectangular ---
void draw_sprite(float x, float y, float w, float h, uint32 sprite_w, uint32 sprite_h, uint32 tex_w, uint32 tex_h, pvr_ptr_t tex, int list, float alpha, float capa)
{
    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;
    pvr_vertex_t vert;

    pvr_poly_cxt_txr(&cxt, list, PVR_TXRFMT_ARGB4444 | PVR_TXRFMT_NONTWIDDLED,
                     tex_w, tex_h, tex, PVR_FILTER_BILINEAR);
    pvr_poly_compile(&hdr, &cxt);
    pvr_prim(&hdr, sizeof(hdr));

    float u1 = (float)sprite_w / tex_w;
    float v1 = (float)sprite_h / tex_h;
	
	// Clamp alpha entre 0 y 1
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    uint32 argb = ((uint32)(alpha * 0xFF) << 24) | 0x00FFFFFF;  // RGB intacto, solo alpha

    vert.argb = argb;
    vert.oargb = 0;
    vert.flags = PVR_CMD_VERTEX;

    vert.x = x; vert.y = y; vert.z = capa; vert.u = 0; vert.v = 0; pvr_prim(&vert, sizeof(vert));
    vert.x = x + w; vert.y = y; vert.u = u1; vert.v = 0; pvr_prim(&vert, sizeof(vert));
    vert.x = x; vert.y = y + h; vert.u = 0; vert.v = v1; pvr_prim(&vert, sizeof(vert));
    vert.flags = PVR_CMD_VERTEX_EOL;
    vert.x = x + w; vert.y = y + h; vert.u = u1; vert.v = v1; pvr_prim(&vert, sizeof(vert));
}

// --- Dibujar bloque sólido ---
void draw_block(Block *b, uint32 color)
{
    pvr_poly_cxt_t cxt;
    pvr_poly_hdr_t hdr;
    pvr_vertex_t vert;

    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    pvr_poly_compile(&hdr, &cxt);
    pvr_prim(&hdr, sizeof(hdr));

    vert.flags = PVR_CMD_VERTEX;
    vert.argb = color; vert.oargb = 0;

    vert.x = b->x; vert.y = b->y; vert.z = 1.0f; pvr_prim(&vert,sizeof(vert));
    vert.x = b->x + b->width; vert.y = b->y; pvr_prim(&vert,sizeof(vert));
    vert.x = b->x; vert.y = b->y + b->height; pvr_prim(&vert,sizeof(vert));
    vert.flags = PVR_CMD_VERTEX_EOL;
    vert.x = b->x + b->width; vert.y = b->y + b->height; pvr_prim(&vert,sizeof(vert));
}

void sprite_load_texture(Sprite *s, const char *file) {
    s->tex = load_png_texture(file, &s->tex_w, &s->tex_h, &s->tex_w, &s->tex_h);
    if(s->tex == 0) {
        printf("Error cargando sprite %s\n", file);
    } else {
        strncpy(s->file, file, sizeof(s->file)-1);
        s->file[sizeof(s->file)-1] = '\0';
    }
}

// Liberar textura
void sprite_free_texture(Sprite *s) {
    if(s->tex) {
        pvr_mem_free(s->tex);
        s->tex = 0;
    }
}





