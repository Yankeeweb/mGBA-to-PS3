/* SPDX-License-Identifier: MIT */
/* 2D framebuffer path only: no 3D, render targets, or post-processing. */
#include "internal.h"

struct rsxkit_bound rsxkit_bound;

void rsxkit_leave_3d(void) {}
void rsxkit_forget_state(void) {}
void rsxkit_3d_shutdown(void) {}
void rsxkit_target_shutdown(void) {}
void rsxkit_post_shutdown(void) {}
void rsxkit_fp_flush(void) {}
