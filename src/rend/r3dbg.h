#ifndef R3DBG_H__
#define R3DBG_H__

#include "base/base_inc.h"

typedef struct {
  v3 p;
  color c;
} D_Vertex; 

#define VERTEX_CHUNK_COUNT 256
typedef struct Vertex_Chunk_Node Vertex_Chunk_Node;
struct Vertex_Chunk_Node {
  D_Vertex *verts;
  s64 count;
  s64 cap;

  Vertex_Chunk_Node *next;
  Vertex_Chunk_Node *prev;
};

typedef struct Vertex_Chunk_List {
  Vertex_Chunk_Node *first;
  Vertex_Chunk_Node *last;


  s64 vertex_count;
  s64 chunk_count;
} Vertex_Chunk_List;

// TODO: Lines are bad right now.. fix dis shit
typedef struct {
  Arena *arena;

  Vertex_Chunk_List tri_list;
  Vertex_Chunk_List line_list;
} R3DBG_Ctx;


void r3dbg_setup(Arena *arena);
R3DBG_Ctx* r3dbg_end();
void r3dbg_tri(D_Vertex v0, D_Vertex v1, D_Vertex v2, b32 add_line);
void r3dbg_quad(D_Vertex center, v3 hdim, b32 add_line);
void r3dbg_frustum(frustum f, color c, b32 add_line);
void r3dbg_cube(m4 model, color c, b32 add_line);

#endif
