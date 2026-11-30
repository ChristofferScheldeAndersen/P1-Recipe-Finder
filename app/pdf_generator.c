#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "hpdf.h"
#include "pdf_generator.h"

#define PAGE_WIDTH       595.28f
#define PAGE_HEIGHT      841.89f
#define LEFT_MARGIN      50.0f
#define RIGHT_MARGIN     50.0f
#define TOP_MARGIN       58.0f
#define BOTTOM_MARGIN    55.0f
#define BODY_FONT_SIZE   10.5f
#define BODY_LINE_HEIGHT 16.0f
#define CONTENT_WIDTH    (PAGE_WIDTH - LEFT_MARGIN - RIGHT_MARGIN)
#define OUTPUT_FILE      "recipe.pdf"
#define FONT_FILE        "C:/Windows/Fonts/arial.ttf"

typedef struct {
    HPDF_Doc pdf;
    HPDF_Page page;
    HPDF_Font font;
    float y;
} PDFContext;

static void start_new_page(PDFContext *ctx)
{
    ctx->page = HPDF_AddPage(ctx->pdf);
    HPDF_Page_SetSize(ctx->page, HPDF_PAGE_SIZE_A4, HPDF_PAGE_PORTRAIT);
    ctx->y = PAGE_HEIGHT - TOP_MARGIN;
}

static void ensure_space(PDFContext *ctx, float height)
{
    if (ctx->y - height < BOTTOM_MARGIN) {
        start_new_page(ctx);
    }
}

static void draw_text(PDFContext *ctx, const char *text,float font_size, float x)
{
    HPDF_Page_BeginText(ctx->page);
    HPDF_Page_SetFontAndSize(ctx->page, ctx->font, font_size);
    HPDF_Page_TextOut(ctx->page, x, ctx->y, text);
    HPDF_Page_EndText(ctx->page);
}

/* Wraps text on spaces and newlines. */
static void write_wrapped(PDFContext *ctx, const char *text, float font_size, float indent)
{
    if (text == NULL) return;

    char line[4096] = "";
    const char *p = text;

    while (*p != '\0') {
        if (*p == '\r') {
            ++p;
            continue;
        }

        if (*p == '\n' || *p == '.') {
            if (line[0] != '\0') {
                ensure_space(ctx, BODY_LINE_HEIGHT);
                draw_text(ctx, line, font_size, LEFT_MARGIN + indent);
                ctx->y -= BODY_LINE_HEIGHT;
                line[0] = '\0';
            } else {
                ensure_space(ctx, BODY_LINE_HEIGHT);
                ctx->y -= BODY_LINE_HEIGHT;
                line[0] = '\0';
            }
            ++p;
            continue;
        }

        while (*p == ' ' || *p == '\t') {
            ++p;
        }

        if (*p == '\0') break;

        const char *word_start = p;

        while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
            ++p;
        }

        size_t word_len = (size_t)(p - word_start);

        if (word_len == 0) continue;

        if (word_len >= sizeof(line) - 1) {
            continue;
        }

        size_t line_len = strlen(line);

        char candidate[4096];
        size_t pos = line_len;

        if (pos > 0) candidate[pos++] = ' ';

        memcpy(candidate + pos, word_start, word_len);
        candidate[pos + word_len] = '\0';

        HPDF_Page_SetFontAndSize(ctx->page, ctx->font, font_size);

        float width = HPDF_Page_TextWidth(ctx->page, candidate);

        if (width > CONTENT_WIDTH - indent && line_len > 0) {
            ensure_space(ctx, BODY_LINE_HEIGHT);
            draw_text(ctx, line, font_size, LEFT_MARGIN + indent);
            ctx->y -= BODY_LINE_HEIGHT;

            memcpy(line, word_start, word_len);
            line[word_len] = '\0';
        } else {
            memcpy(line, candidate, pos + word_len + 1);
        }
    }

    if (line[0] != '\0') {
        ensure_space(ctx, BODY_LINE_HEIGHT);
        draw_text(ctx, line, font_size, LEFT_MARGIN + indent);
        ctx->y -= BODY_LINE_HEIGHT;
    }
}

static void write_heading(PDFContext *ctx, const char *heading)
{
    ctx->y -= 8.0f;
    ensure_space(ctx, 28.0f);
    draw_text(ctx, heading, 14.0f, LEFT_MARGIN);
    ctx->y -= 23.0f;
}

int export_recipe_pdf(cJSON *recipe)
{
    if (recipe == NULL) return 0;

    cJSON *name = cJSON_GetObjectItem(recipe, "name");
    cJSON *ingredients = cJSON_GetObjectItem(recipe, "ingredients");
    cJSON *instructions = cJSON_GetObjectItem(recipe, "instructions");

    if (!cJSON_IsString(name) || !cJSON_IsArray(ingredients)) {
        return 0;
    }

    PDFContext ctx;
    memset(&ctx, 0, sizeof(ctx));

    ctx.pdf = HPDF_New(NULL, NULL);
    if (ctx.pdf == NULL) return 0;

    if (HPDF_UseUTFEncodings(ctx.pdf) != HPDF_OK) {
        HPDF_Free(ctx.pdf);
        return 0;
    }

    /* Uses Arial from Windows. */
    const char *font_name = HPDF_LoadTTFontFromFile(
        ctx.pdf, FONT_FILE, HPDF_TRUE
    );

    if (font_name == NULL) {
        HPDF_Free(ctx.pdf);
        return 0;
    }

    ctx.font = HPDF_GetFont(ctx.pdf, font_name, "UTF-8");

    if (ctx.font == NULL) {
        HPDF_Free(ctx.pdf);
        return 0;
    }

    start_new_page(&ctx);

    /* Recipe title */
    write_wrapped(&ctx, name->valuestring, 21.0f, 0.0f);
    ctx.y -= 12.0f;

    /* Ingredients */
    write_heading(&ctx, "Ingredients");

    cJSON *ingredient = NULL;

    cJSON_ArrayForEach(ingredient, ingredients) {
        cJSON *ingredient_name =
            cJSON_GetObjectItem(ingredient, "name");

        cJSON *amount =
            cJSON_GetObjectItem(ingredient, "amount");

        cJSON *unit =
            cJSON_GetObjectItem(ingredient, "unit");

        char line[1024] = "- ";

        if (cJSON_IsNumber(amount)) {
            char amount_text[64];

            snprintf(amount_text, sizeof(amount_text),
                     "%g", amount->valuedouble);

            strncat(line, amount_text,
                    sizeof(line) - strlen(line) - 1);

            strncat(line, " ",
                    sizeof(line) - strlen(line) - 1);
        }

        if (cJSON_IsString(unit) && unit->valuestring[0] != '\0') {
            strncat(line, unit->valuestring,
                    sizeof(line) - strlen(line) - 1);

            strncat(line, " ",
                    sizeof(line) - strlen(line) - 1);
        }

        if (cJSON_IsString(ingredient_name)) {
            strncat(line, ingredient_name->valuestring,
                    sizeof(line) - strlen(line) - 1);
        }

        write_wrapped(&ctx, line, BODY_FONT_SIZE, 8.0f);
    }

    /* Instructions */
    write_heading(&ctx, "Instructions");

    if (cJSON_IsString(instructions)) {
        write_wrapped(&ctx, instructions->valuestring,
                      BODY_FONT_SIZE, 0.0f);
    } else {
        write_wrapped(&ctx, "No instructions available.",
                      BODY_FONT_SIZE, 0.0f);
    }

    /* Save PDF */
    HPDF_STATUS status = HPDF_SaveToFile(ctx.pdf, OUTPUT_FILE);

    HPDF_Free(ctx.pdf);

    return status == HPDF_OK;
}