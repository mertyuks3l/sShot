#include "undo.h"

#include <stdlib.h>

typedef struct UndoNode {
    SDL_Surface *surface;
    SDL_FRect rect;
    struct UndoNode *next;
} UndoNode;

static UndoNode *undo_stack = NULL;

void undo_push(const Image *image)
{
    UndoNode *node = malloc(sizeof(*node));
    if (!node)
        return;

    node->surface = SDL_DuplicateSurface(image->surface);
    if (!node->surface) {
        free(node);
        return;
    }
    node->rect = image->rect;
    node->next = undo_stack;
    undo_stack = node;
}

bool undo_pop(Image *image, SDL_Renderer *renderer)
{
    UndoNode *top = undo_stack;
    if (!top)
        return false;

    if (!image_set_surface(image, renderer, top->surface))
        return false; /* keep the entry so the undo can be retried */

    image->rect = top->rect;
    undo_stack = top->next;
    free(top); /* the surface now belongs to the image */
    return true;
}

void undo_drop(void)
{
    UndoNode *top = undo_stack;
    if (!top)
        return;
    undo_stack = top->next;
    SDL_DestroySurface(top->surface);
    free(top);
}

void undo_clear(void)
{
    while (undo_stack) {
        UndoNode *node = undo_stack;
        undo_stack = node->next;
        SDL_DestroySurface(node->surface);
        free(node);
    }
}
