#include "pdf_generator.h"

#include <hpdf.h>
#include <stdio.h>
#include <string.h>

// Page text area and line spacing in PDF points
#define PDF_LEFT 50.0f
#define PDF_RIGHT 545.0f
#define PDF_TOP 792.0f
#define PDF_BOTTOM 50.0f
#define PDF_LINE_HEIGHT 15.0f

// Struct for the PDF
typedef struct {
    HPDF_Doc pdf;
    HPDF_Page page;
    HPDF_Font font;
    float y;
} PdfWriter;

// Adds a portrait A4 page and resets the text position to the top.
static int pdf_new_page(PdfWriter *writer) {
    writer->page = HPDF_AddPage(writer->pdf);
    if (writer->page == NULL) {
        return 0;
    }

    HPDF_Page_SetSize(writer->page, HPDF_PAGE_SIZE_A4, HPDF_PAGE_PORTRAIT);
    writer->y = PDF_TOP;
    return 1;
}

// Writes a line and starts a new page if the current one is full.
static int pdf_write_line(PdfWriter *writer, const char *line) {
    if (writer->y < PDF_BOTTOM && !pdf_new_page(writer)) {
        return 0;
    }

    HPDF_Page_BeginText(writer->page);
    HPDF_Page_SetFontAndSize(writer->page, writer->font, 11.0f);
    HPDF_Page_TextOut(writer->page, PDF_LEFT, writer->y, line);
    HPDF_Page_EndText(writer->page);
    writer->y -= PDF_LINE_HEIGHT;
    return 1;
}

// Wraps text to the page width and preserves line breaks in the instructions.
static int pdf_write_text(PdfWriter *writer, const char *text) {
    const char *cursor = text;

    while (cursor != NULL && *cursor != '\0') {
        // Processes one paragraph at a time. Paragraphs are separated by line breaks.
        const char *paragraph_end = strchr(cursor, '\n');
        size_t paragraph_length = paragraph_end != NULL
                                      ? (size_t)(paragraph_end - cursor)
                                      : strlen(cursor);

        while (paragraph_length > 0 && cursor[paragraph_length - 1] == '\r') {
            paragraph_length--;
        }

        if (paragraph_length == 0) {
            if (!pdf_write_line(writer, "")) {
                return 0;
            }
        }
        else {
            size_t start = 0;
            while (start < paragraph_length) {
                size_t end = start;
                size_t last_space = (size_t)-1;
                char line[1024];

                // Measures text until the next character would exceed the page width.
                while (end < paragraph_length &&
                       end - start < sizeof(line) - 1) {
                    size_t length = end - start + 1;
                    memcpy(line, cursor + start, length);
                    line[length] = '\0';
                    if (HPDF_Page_TextWidth(writer->page, line) >
                        PDF_RIGHT - PDF_LEFT) {
                        break;
                    }
                    if (cursor[end] == ' ' || cursor[end] == '\t') {
                        last_space = end;
                    }
                    end++;
                }

                // Prefers splitting lines at spaces to avoid breaking words.
                if (end < paragraph_length && last_space != (size_t)-1 &&
                    last_space >= start) {
                    end = last_space;
                }
                else if (end == start) {
                    end++;
                }

                size_t length = end - start;
                memcpy(line, cursor + start, length);
                line[length] = '\0';
                if (!pdf_write_line(writer, line)) {
                    return 0;
                }
                start = end;
                while (start < paragraph_length &&
                       (cursor[start] == ' ' || cursor[start] == '\t')) {
                    start++;
                }
            }
        }

        if (paragraph_end == NULL) {
            break;
        }
        cursor = paragraph_end + 1;
    }

    return 1;
}

// Writes a larger heading and leaves space below it.
static int pdf_write_heading(PdfWriter *writer, const char *heading) {
    if (writer->y < PDF_BOTTOM + 20.0f && !pdf_new_page(writer)) {
        return 0;
    }

    writer->y -= 8.0f;
    HPDF_Page_BeginText(writer->page);
    HPDF_Page_SetFontAndSize(writer->page, writer->font, 16.0f);
    HPDF_Page_TextOut(writer->page, PDF_LEFT, writer->y, heading);
    HPDF_Page_EndText(writer->page);
    writer->y -= 20.0f;
    return 1;
}

// Creates recipe.pdf with the recipe name, ingredients and instructions.
int export_recipe_pdf(const cJSON *recipe) {
    cJSON *name;
    cJSON *ingredients;
    cJSON *instructions;
    PdfWriter writer = {0};

    if (!cJSON_IsObject(recipe)) {
        return 0;
    }

    // Retrieves the fields from the recipe's JSON object needed in the PDF.
    name = cJSON_GetObjectItem((cJSON *)recipe, "name");
    ingredients = cJSON_GetObjectItem((cJSON *)recipe, "ingredients");
    instructions = cJSON_GetObjectItem((cJSON *)recipe, "instructions");

    // Creates a new PDF document.
    writer.pdf = HPDF_New(NULL, NULL);
    if (writer.pdf == NULL) {
        return 0;
    }

    writer.font = HPDF_GetFont(writer.pdf, "Helvetica", NULL);
    if (writer.font == NULL || !pdf_new_page(&writer)) {
        HPDF_Free(writer.pdf);
        return 0;
    }

    if (cJSON_IsString(name) && !pdf_write_heading(&writer, name->valuestring)) {
        HPDF_Free(writer.pdf);
        return 0;
    }

    if (!pdf_write_heading(&writer, "INGREDIENTS:")) {
        HPDF_Free(writer.pdf);
        return 0;
    }

    // Formats each ingredient with its amount and unit, if present.
    cJSON *ingredient = NULL;
    cJSON_ArrayForEach(ingredient, ingredients) {
        cJSON *ingredient_name = cJSON_GetObjectItem(ingredient, "name");
        cJSON *amount = cJSON_GetObjectItem(ingredient, "amount");
        cJSON *unit = cJSON_GetObjectItem(ingredient, "unit");
        char amount_text[64] = "";
        char line[1024];

        if (!cJSON_IsString(ingredient_name)) {
            continue;
        }
        if (cJSON_IsNumber(amount)) {
            snprintf(amount_text, sizeof(amount_text), "%.3g", amount->valuedouble);
        }

        if (amount_text[0] != '\0' && cJSON_IsString(unit)) {
            snprintf(line, sizeof(line), "- %s %s %s", amount_text,
                     unit->valuestring, ingredient_name->valuestring);
        }
        else if (amount_text[0] != '\0') {
            snprintf(line, sizeof(line), "- %s %s", amount_text,
                     ingredient_name->valuestring);
        }
        else if (cJSON_IsString(unit)) {
            snprintf(line, sizeof(line), "- %s %s", unit->valuestring,
                     ingredient_name->valuestring);
        }
        else {
            snprintf(line, sizeof(line), "- %s", ingredient_name->valuestring);
        }

        if (!pdf_write_text(&writer, line)) {
            HPDF_Free(writer.pdf);
            return 0;
        }
    }

    if (!pdf_write_heading(&writer, "INSTRUCTIONS:") ||
        (cJSON_IsString(instructions) &&
         !pdf_write_text(&writer, instructions->valuestring))) {
        HPDF_Free(writer.pdf);
        return 0;
    }

    // Saves to the fixed filename.
    HPDF_STATUS status = HPDF_SaveToFile(writer.pdf, "recipe.pdf");
    HPDF_Free(writer.pdf);
    return status == HPDF_OK;
}
