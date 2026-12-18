/*
 * Undo stack: each entry is a full copy of the image before an edit.
 */

#ifndef UNDO_H
#define UNDO_H

#include "image.h"

/* Save a copy of the current image. */
void undo_push(const Image *image);

/* Restore the last saved image. Returns false if there was nothing to undo. */
bool undo_pop(Image *image, SDL_Renderer *renderer);

/* Forget the last saved image without restoring it. */
void undo_drop(void);

void undo_clear(void);

#endif /* UNDO_H */
