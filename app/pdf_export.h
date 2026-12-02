#ifndef PDF_EXPORT_H
#define PDF_EXPORT_H

#include "cJSON.h"

//Eksporterer opskriften i recipe.pdf
//Programmet vil returnerer 1 ved print af pdf og ellers 0 hvis pdfen ikke kunne genereres
int export_recipe_pdf(const cJSON *recipe);

#endif
