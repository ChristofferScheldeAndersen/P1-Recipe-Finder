#ifndef PDF_EXPORT_H
#define PDF_EXPORT_H

#include "cJSON.h"

/* Exports a recipe to recipe.pdf in the current working directory.
   Returns 1 on success and 0 if the PDF could not be created. */
int export_recipe_pdf(const cJSON *recipe);

#endif
