#ifndef PDF_EXPORT_H
#define PDF_EXPORT_H

#include "cJSON.h"

/* Eksporterer en opskrift til recipe.pdf i programmets aktuelle mappe.
   Returnerer 1 ved succes og ellers 0, hvis PDF'en ikke kunne oprettes. */
int export_recipe_pdf(const cJSON *recipe);

#endif
