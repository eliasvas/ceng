#include "r3dbg.h"
#include "rend/rend_inc.h"

// TODO: Have a stack API to set the primitive! AND color? maybe not..

static R3DBG_Ctx g_rdbg_ctx;

void r3dbg_setup(Arena *arena) {
  M_ZERO_STRUCT(&g_rdbg_ctx);
  g_rdbg_ctx.arena = arena;
}

R3DBG_Ctx* r3dbg_end() {
  return &g_rdbg_ctx;
}
// TODO: Most of the time we are adding multiple vertices, maybe just resize before that and put em in no ifs or buts
void r3dbg_add_vertex_tri_list(D_Vertex v) {
  TIME_BLOCK("R3D_Debug_Build");
  Vertex_Chunk_List *tri_list = &g_rdbg_ctx.tri_list;

  // If we dont have enough space we must allocate a new chunk
  if (!tri_list->last || tri_list->first->count >= tri_list->first->cap) {
    Vertex_Chunk_Node *new_chunk = arena_push_array(g_rdbg_ctx.arena, Vertex_Chunk_Node, 1);
    new_chunk->count= 0;
    new_chunk->cap = VERTEX_CHUNK_COUNT;
    new_chunk->verts = arena_push_array_nz(g_rdbg_ctx.arena, D_Vertex, new_chunk->cap); 
    dll_push_back(tri_list->first, tri_list->last, new_chunk);
    tri_list->chunk_count+=1;
  }

  // Finally push the vertex to the non-filled chunk node
  Vertex_Chunk_Node *node = tri_list->last;
  node->verts[node->count++] = v;
  tri_list->vertex_count += 1;
}

void r3dbg_add_vertex_line_list(D_Vertex v) {
  TIME_BLOCK("R3D_Debug_Build");
  Vertex_Chunk_List *line_list = &g_rdbg_ctx.line_list;

  // If we dont have enough space we must allocate a new chunk
  if (!line_list->last || line_list->first->count >= line_list->first->cap) {
    Vertex_Chunk_Node *new_chunk = arena_push_array(g_rdbg_ctx.arena, Vertex_Chunk_Node, 1);
    new_chunk->count= 0;
    new_chunk->cap = VERTEX_CHUNK_COUNT;
    new_chunk->verts = arena_push_array_nz(g_rdbg_ctx.arena, D_Vertex, new_chunk->cap); 
    dll_push_back(line_list->first, line_list->last, new_chunk);
    line_list->chunk_count+=1;
  }

  // Finally push the vertex to the non-filled chunk node
  Vertex_Chunk_Node *node = line_list->last;
  node->verts[node->count++] = v;
  line_list->vertex_count += 1;
}

void r3dbg_add_vertex(D_Vertex v, b32 add_line) {
  r3dbg_add_vertex_tri_list(v);

  if (add_line) {
    v.c = CLR_BLACK;
    r3dbg_add_vertex_line_list(v);
  }
}


void r3dbg_tri(D_Vertex v0, D_Vertex v1, D_Vertex v2, b32 add_line) {
  r3dbg_add_vertex(v0, add_line);
  r3dbg_add_vertex(v1, add_line);
  r3dbg_add_vertex(v2, add_line);
}

void r3dbg_quad(D_Vertex center, v3 hdim, b32 add_line) {
  r3dbg_tri(
    (D_Vertex) {.p = v3_add(center.p, v3m(1*hdim.x, 0*hdim.y, 0*hdim.z)), .c = center.c},
    (D_Vertex) {.p = v3_add(center.p, v3m(1*hdim.x, 1*hdim.y, 0*hdim.z)), .c = center.c},
    (D_Vertex) {.p = v3_add(center.p, v3m(0*hdim.x, 1*hdim.y, 0*hdim.z)), .c = center.c},
    add_line
  );
  r3dbg_tri(
    (D_Vertex) {.p = v3_sub(center.p, v3m(1*hdim.x, 0*hdim.y, 0*hdim.z)), .c = center.c},
    (D_Vertex) {.p = v3_sub(center.p, v3m(1*hdim.x, 1*hdim.y, 0*hdim.z)), .c = center.c},
    (D_Vertex) {.p = v3_sub(center.p, v3m(0*hdim.x, 1*hdim.y, 0*hdim.z)), .c = center.c},
    add_line
  );
}

void r3dbg_frustum(frustum f, color c, b32 add_line) {
  D_Vertex frustum[8] = {
    (D_Vertex) {.p = f.points[0], .c = c},
    (D_Vertex) {.p = f.points[1], .c = c},
    (D_Vertex) {.p = f.points[2], .c = c},
    (D_Vertex) {.p = f.points[3], .c = c},
    (D_Vertex) {.p = f.points[4], .c = c},
    (D_Vertex) {.p = f.points[5], .c = c},
    (D_Vertex) {.p = f.points[6], .c = c},
    (D_Vertex) {.p = f.points[7], .c = c},
  };

  D_Vertex verts[] = {
    frustum[0], frustum[1], frustum[3],
    frustum[0], frustum[3], frustum[2],
    frustum[4], frustum[6], frustum[7],
    frustum[4], frustum[7], frustum[5],
    frustum[0], frustum[4], frustum[5],
    frustum[0], frustum[5], frustum[1],
    frustum[2], frustum[3], frustum[7],
    frustum[2], frustum[7], frustum[6],
    frustum[0], frustum[2], frustum[6],
    frustum[0], frustum[6], frustum[4],
    frustum[1], frustum[5], frustum[7],
    frustum[1], frustum[7], frustum[3],
  };

  for (s32 vidx= 0; vidx < (s32)ARRAY_COUNT(verts); vidx+=1) {
    r3dbg_add_vertex(verts[vidx], add_line);
  }
}

typedef enum {
  CF_FRONT_BL,
  CF_FRONT_TL,
  CF_FRONT_TR,
  CF_FRONT_BR,

  CF_BACK_BL,
  CF_BACK_TL,
  CF_BACK_TR,
  CF_BACK_BR,

  CF_COUNT,
} CUBE_FACES;

void r3dbg_cube(m4 model, color c, b32 add_line) { 
  D_Vertex cube_verts[CF_COUNT] = {
    [CF_FRONT_BL] = {.p = v3m(-0.5f, -0.5f, +0.5f), .c = c},
    [CF_FRONT_TL] = {.p = v3m(-0.5f, +0.5f, +0.5f), .c = c},
    [CF_FRONT_TR] = {.p = v3m(+0.5f, +0.5f, +0.5f), .c = c},
    [CF_FRONT_BR] = {.p = v3m(+0.5f, -0.5f, +0.5f), .c = c},

    [CF_BACK_BL] = {.p = v3m(-0.5f, -0.5f, -0.5f), .c = c},
    [CF_BACK_TL] = {.p = v3m(-0.5f, +0.5f, -0.5f), .c = c},
    [CF_BACK_TR] = {.p = v3m(+0.5f, +0.5f, -0.5f), .c = c},
    [CF_BACK_BR] = {.p = v3m(+0.5f, -0.5f, -0.5f), .c = c},
  };

  // 0. Transform the cube vertices with the model matrix
  for (s32 vidx = 0; vidx < (s32)ARRAY_COUNT(cube_verts); vidx+=1) {
    v4 v = m4_multv(model, v4_from_v3(cube_verts[vidx].p, 1));
    cube_verts[vidx].p = v3m(v.x/v.w, v.y/v.w, v.z/v.w);
  }

  // 1. Draw the cube
  u32 cube_indices[] = {
    // Near (+Z)
    CF_FRONT_BL,CF_FRONT_TR,CF_FRONT_TL,
    CF_FRONT_BL,CF_FRONT_BR,CF_FRONT_TR,

    // Far (-Z)
    CF_BACK_BL,CF_BACK_TL,CF_BACK_TR,
    CF_BACK_BL,CF_BACK_TR,CF_BACK_BR,

    // Left (-X)
    CF_FRONT_BL,CF_FRONT_TL,CF_BACK_TL,
    CF_FRONT_BL,CF_BACK_TL,CF_BACK_BL,

    // Right (+X)
    CF_FRONT_BR,CF_BACK_BR,CF_BACK_TR,
    CF_FRONT_BR,CF_BACK_TR,CF_FRONT_TR,

    // Top (+Y)
    CF_FRONT_TL,CF_FRONT_TR,CF_BACK_TR,
    CF_FRONT_TL,CF_BACK_TR,CF_BACK_TL,

    // Bottom (-Z)
    CF_FRONT_BL,CF_BACK_BL,CF_BACK_BR,
    CF_FRONT_BL,CF_BACK_BR,CF_FRONT_BR,
  };
  for (s32 cubeidx = 0; cubeidx < (s32)ARRAY_COUNT(cube_indices); cubeidx+=1) {
    r3dbg_add_vertex(cube_verts[cube_indices[cubeidx]], false);
  }

  // 2. (Optional) Draw the line
  if (add_line) {
    u32 indices[] = {
      // Near
      CF_FRONT_BL, CF_FRONT_BR,
      CF_FRONT_BR, CF_FRONT_TR,
      CF_FRONT_TR, CF_FRONT_TL,
      CF_FRONT_TL, CF_FRONT_BL,
      // Far
      CF_BACK_BL, CF_BACK_BR,
      CF_BACK_BR, CF_BACK_TR,
      CF_BACK_TR, CF_BACK_TL,
      CF_BACK_TL, CF_BACK_BL,
      // Inters
      CF_BACK_BL, CF_FRONT_BL,
      CF_BACK_BR, CF_FRONT_BR,
      CF_BACK_TL, CF_FRONT_TL,
      CF_BACK_TR, CF_FRONT_TR,
    };
    for (s32 i = 0; i < (s32)ARRAY_COUNT(indices); ++i) {
      D_Vertex v = cube_verts[indices[i]];
      v.c = CLR_BLACK;
      r3dbg_add_vertex_line_list(v);
    }
  }
}
