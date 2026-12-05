#include "Stdafx.h"
#include "Core/Core.h"
#include "Media/GTKDrawEngine.h"
#include <pango/pangocairo.h>
#include <string.h>

static Bool TestDraw(NN<Media::GTKDrawImage> img, NN<Media::DrawFont> font, NN<Media::DrawBrush> brush, Text::CStringNN text, Bool rotated, Bool italic)
{
	cairo_surface_t *reference = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 256, 128);
	cairo_t *cr = cairo_create(reference);
	PangoLayout *layout = pango_cairo_create_layout(cr);
	PangoFontDescription *desc = pango_font_description_new();
	pango_font_description_set_family(desc, "DejaVu Sans");
	pango_font_description_set_absolute_size(desc, 32 * PANGO_SCALE);
	pango_font_description_set_weight(desc, PANGO_WEIGHT_BOLD);
	pango_font_description_set_style(desc, italic ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);
	pango_layout_set_font_description(layout, desc);
	pango_font_description_free(desc);
	pango_layout_set_single_paragraph_mode(layout, TRUE);
	pango_layout_set_text(layout, (const char*)text.v.Ptr(), (int)text.leng);
	PangoRectangle ink;
	PangoRectangle logical;
	pango_layout_get_pixel_extents(layout, &ink, &logical);
	Math::Size2DDbl size = img->GetTextSize(font, text);
	Bool ok = size.x == (logical.width > ink.x + ink.width ? logical.width : ink.x + ink.width) + 2.0 &&
		size.y == (logical.height > ink.y + ink.height ? logical.height : ink.y + ink.height) + 2.0;
	cairo_set_source_rgba(cr, 1, 1, 1, 1);
	if (rotated)
	{
		cairo_translate(cr, 40, 100);
		cairo_rotate(cr, -1.5707963267948966);
		cairo_move_to(cr, 0, 0);
		ok = img->DrawStringRot(Math::Coord2DDbl(40, 100), text, font, brush, 90) && ok;
	}
	else
	{
		cairo_move_to(cr, 10, 10);
		ok = img->DrawString(Math::Coord2DDbl(10, 10), text, font, brush) && ok;
	}
	pango_cairo_show_layout(cr, layout);
	cairo_surface_flush(reference);
	cairo_surface_t *actual = (cairo_surface_t*)img->GetSurface();
	cairo_surface_flush(actual);
	ok = ok && memcmp(cairo_image_surface_get_data(reference), cairo_image_surface_get_data(actual), 256 * 128 * 4) == 0;
	int fallbackUnknown = pango_layout_get_unknown_glyphs_count(layout);
	PangoAttrList *attrs = pango_attr_list_new();
	pango_attr_list_insert(attrs, pango_attr_fallback_new(FALSE));
	pango_layout_set_attributes(layout, attrs);
	pango_attr_list_unref(attrs);
	if (pango_layout_get_unknown_glyphs_count(layout) > fallbackUnknown)
	{
		cairo_save(cr);
		cairo_identity_matrix(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
		cairo_paint(cr);
		cairo_restore(cr);
		cairo_move_to(cr, rotated ? 0 : 10, rotated ? 0 : 10);
		pango_cairo_show_layout(cr, layout);
		cairo_surface_flush(reference);
		ok = ok && memcmp(cairo_image_surface_get_data(reference), cairo_image_surface_get_data(actual), 256 * 128 * 4) != 0;
	}
	g_object_unref(layout);
	cairo_destroy(cr);
	cairo_surface_destroy(reference);
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Media::GTKDrawEngine eng;
	NN<Media::DrawImage> image;
	if (!eng.CreateImage32(Math::Size2D<UIntOS>(256, 128), Media::AT_ALPHA).SetTo(image))
		return 1;
	NN<Media::GTKDrawImage> img = NN<Media::GTKDrawImage>::ConvertFrom(image);
	NN<Media::DrawFont> font = img->NewFontPx(CSTR("DejaVu Sans"), 32, (Media::DrawEngine::DrawFontStyle)(Media::DrawEngine::DFS_BOLD | Media::DrawEngine::DFS_ITALIC), 0);
	NN<Media::DrawFont> boldFont = img->NewFontPx(CSTR("DejaVu Sans"), 32, Media::DrawEngine::DFS_BOLD, 0);
	NN<Media::DrawFont> clone = img->CloneFont(boldFont);
	NN<Media::DrawBrush> brush = img->NewBrushARGB(0xffffffff);
	const UTF8Char text[] = "A\xe4\xb8\xad\xf0\xa0\x80\x80Z";
	Bool ok = TestDraw(img, font, brush, Text::CStringNN(text, sizeof(text) - 2), false, true);
	cairo_t *cr = (cairo_t*)img->GetCairo();
	cairo_save(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
	cairo_paint(cr);
	cairo_restore(cr);
	ok = TestDraw(img, clone, brush, Text::CStringNN(text, sizeof(text) - 2), true, false) && ok;
	cairo_save(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
	cairo_paint(cr);
	cairo_restore(cr);
	ok = img->DrawStringB(Math::Coord2DDbl(10, 10), Text::CStringNN(text, sizeof(text) - 2), font, brush, 2) && ok;
	cairo_surface_t *surface = (cairo_surface_t*)img->GetSurface();
	cairo_surface_flush(surface);
	const UInt32 *pixels = (const UInt32*)cairo_image_surface_get_data(surface);
	Bool found = false;
	for (UIntOS y = 0; y < 128; y++)
	{
		for (UIntOS x = 35; x < 128; x++)
		{
			if (pixels[y * 256 + x] != 0)
				found = true;
		}
	}
	ok = found && ok;
	img->DelBrush(brush);
	img->DelFont(clone);
	img->DelFont(boldFont);
	img->DelFont(font);
	eng.DeleteImage(img);
	return ok ? 0 : 1;
}
