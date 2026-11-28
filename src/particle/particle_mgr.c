#include "particle_mgr.h"
#include "game.h"

void particle_mgr_init(Particle_Mgr *pmgr, Arena *arena) {
  pmgr->arena = arena;
  pmgr->max_particles = 2048;
  pmgr->particles = arena_push_array(pmgr->arena, Particle, pmgr->max_particles);
  pmgr->first_free_particle_idx = 0;
  pmgr->particle_next_idx = 1;
}

b32 particle_active(Particle *particle) {
  return (particle->next_free_idx == 0);
}

Particle *particle_mgr_new_particle(Particle_Mgr *pmgr) {
  if (pmgr->first_free_particle_idx) {
    s64 free_idx = pmgr->first_free_particle_idx;
    pmgr->first_free_particle_idx = pmgr->particles[free_idx].next_free_idx;
    M_ZERO_STRUCT(&pmgr->particles[free_idx]);
    return &pmgr->particles[free_idx];
  }
  return &pmgr->particles[pmgr->particle_next_idx++];
}

void particle_mgr_kill_particle(Particle_Mgr *pmgr, Particle *particle) {
  s64 free_idx = pmgr->first_free_particle_idx;
  particle->next_free_idx = free_idx;
  pmgr->first_free_particle_idx = (UINT_FROM_PTR(particle) - UINT_FROM_PTR(pmgr->particles)) / sizeof(Particle);
}

Particle_Emitter *particle_mgr_new_emitter(Particle_Mgr *pmgr) {
  Particle_Emitter *emitter = arena_push_array(pmgr->arena, Particle_Emitter, 1);
  dll_push_back(pmgr->emitter_first, pmgr->emitter_last, emitter);
  // Default values for pos,vel, col, hdim (you can override them)
  emitter->pos = v3m(0,0,0);
  emitter->vel = v3m(0,10,0);
  emitter->col = CLR_YELLOW;
  emitter->hdim = v3m(0.2,0.2,0.2);
  emitter->particle_life_min = 0.4;
  emitter->particle_life_max = 3.4;
  emitter->sec_per_particle = 0.1;
  emitter->lifespan = F32_MAX;
  
  return emitter;
}
void particle_mgr_kill_emitter(Particle_Mgr *pmgr, Particle_Emitter *emitter) {
  dll_remove(pmgr->emitter_first, pmgr->emitter_last, emitter);
  M_ZERO_STRUCT(emitter);
  sll_stack_push(pmgr->free_emitter_nodes, emitter);
}

void particle_mgr_update(Particle_Mgr *pmgr, f32 dt) {
  TIME_BLOCK("Particles_Update");
  // Spawn the new particles from the emitters
  for (Particle_Emitter *emitter = pmgr->emitter_first; emitter != nullptr;) {
    Particle_Emitter *next = emitter->next;

    emitter->sec_counter += dt;
    while (emitter->sec_counter > emitter->sec_per_particle) {
      emitter->sec_counter -= emitter->sec_per_particle;
      Particle *p = particle_mgr_new_particle(pmgr);

      // Naive heterogeneity
      p->pos = emitter->pos;
      p->vel = v3_multf(v3_add(emitter->vel, v3m(2*(brand_f01()-0.5), 0, 2*(brand_f01()-0.5))), 0.5*brand_f01()+0.5);
      p->col = v4_multf(emitter->col, 0.3*brand_f01()+0.7);
      p->hdim = v3_multf(emitter->hdim, 0.8*brand_f01()+0.5);
      p->lifespan = brand_frange(emitter->particle_life_min, emitter->particle_life_max);
    }

    emitter->lifespan -= dt;
    if (emitter->lifespan <= 0) {
      particle_mgr_kill_emitter(pmgr, emitter);
    }
    emitter = next;
  }

  for (s64 particle_idx = 0; particle_idx < pmgr->particle_next_idx; particle_idx+=1) {
    Particle *p = &pmgr->particles[particle_idx];
    if (particle_active(p)) {
      p->pos = v3_add(p->pos, v3_multf(p->vel,dt));
      p->lifespan -= dt;
      if (p->lifespan <= 0) {
        particle_mgr_kill_particle(pmgr, p);
      }
    }
  }
}

// FIXME: slowest code in the universe
void particle_mgr_render(Game_State *gs, Particle_Mgr *pmgr) {
  TIME_BLOCK("Particles_Render");
  CSM_Opt csm_opt = csm_opt_default();
  // FIXME: Should be transparent!
  R3D_Ctx* particle_pass = r3dc_begin_forward(gs->frame_arena, gs->game_viewport, &gs->cam, &csm_opt, 0);
  for (s64 particle_idx = 0; particle_idx < pmgr->particle_next_idx; particle_idx+=1) {
    Particle *p = &pmgr->particles[particle_idx];

    if (particle_active(p)) {

#if 0
      D_Vertex v = (D_Vertex) {.p = p->pos, .c = v4_multf(p->col, MIN(p->lifespan, 1.0))};
      r3dbg_quad(v, v3_multf(p->hdim, 2));
#else
      m4 model = m4_mult(m4_translate(p->pos),m4_scale(v3_multf(p->hdim, 2.0f)));
      r3dc_imm_xy_face(particle_pass, OGL_PRIM_TYPE_TRIANGLE, p->col, model);
#endif
    }
  }
  r3dc_end(particle_pass);

}
