/**************************************************************************/
/*  test_font_variation.cpp                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_font_variation)

#include "scene/resources/font.h"
#include "servers/text/text_server.h"

#include "modules/modules_enabled.gen.h" // For freetype.

namespace TestFontVariation {

#ifdef MODULE_FREETYPE_ENABLED

static Ref<FontVariation> make_variable_font() {
	Ref<FontFile> font_file;
	font_file.instantiate();
	REQUIRE_EQ(font_file->load_dynamic_font("tests/data/font/Inter-ASCII.ttf"), OK);

	Ref<FontVariation> font_variation;
	font_variation.instantiate();
	font_variation->set_base_font(font_file);
	return font_variation;
}

static RID get_primary_rid(const Ref<FontVariation> &p_font) {
	const TypedArray<RID> rids = p_font->get_rids();
	REQUIRE_EQ(rids.size(), 1);
	return rids[0];
}

#endif // MODULE_FREETYPE_ENABLED

TEST_CASE("[FontVariation] Variable font exposes expected axes") {
#ifdef MODULE_FREETYPE_ENABLED
	Ref<FontVariation> font = make_variable_font();
	const Dictionary axes = font->get_supported_variation_list();
	const uint32_t optical_size_tag = TextServer::name_to_tag("opsz");
	const uint32_t weight_tag = TextServer::name_to_tag("wght");

	REQUIRE(axes.has(optical_size_tag));
	REQUIRE(axes.has(weight_tag));

	const Vector3 optical_size_axis = axes[optical_size_tag];
	const Vector3 weight_axis = axes[weight_tag];

	// Inter's subsetted variable-font fixture has optical size 14..32 (default 14)
	// and weight 100..900 (default 400). These values are useful regression checks
	// for the actual OpenType variation data, not merely FontVariation setters.
	CHECK_EQ(optical_size_axis, Vector3(14.0, 32.0, 14.0));
	CHECK_EQ(weight_axis, Vector3(100.0, 900.0, 400.0));
#endif
}

TEST_CASE("[FontVariation] Variation coordinates are normalized for cache lookup") {
#ifdef MODULE_FREETYPE_ENABLED
	Ref<FontVariation> font = make_variable_font();
	const uint32_t weight_tag = TextServer::name_to_tag("wght");

	Dictionary default_coordinates;
	font->set_variation_opentype(default_coordinates);
	const RID default_rid = get_primary_rid(font);

	Dictionary minimum_coordinates;
	minimum_coordinates[weight_tag] = 100.0;
	font->set_variation_opentype(minimum_coordinates);
	const RID minimum_rid = get_primary_rid(font);
	CHECK_NE(minimum_rid, default_rid);

	Dictionary below_minimum_coordinates;
	below_minimum_coordinates[weight_tag] = -1000.0;
	font->set_variation_opentype(below_minimum_coordinates);
	CHECK_EQ(get_primary_rid(font), minimum_rid);

	Dictionary maximum_coordinates;
	maximum_coordinates[weight_tag] = 900.0;
	font->set_variation_opentype(maximum_coordinates);
	const RID maximum_rid = get_primary_rid(font);
	CHECK_NE(maximum_rid, default_rid);
	CHECK_NE(maximum_rid, minimum_rid);

	Dictionary above_maximum_coordinates;
	above_maximum_coordinates[weight_tag] = 2000.0;
	font->set_variation_opentype(above_maximum_coordinates);
	CHECK_EQ(get_primary_rid(font), maximum_rid);

	// Axis names and numeric OpenType tags are documented aliases and should
	// resolve to the same cached variation.
	Dictionary named_coordinates;
	named_coordinates["wght"] = 100.0;
	font->set_variation_opentype(named_coordinates);
	CHECK_EQ(get_primary_rid(font), minimum_rid);

	// Unsupported axes must not create an effective variation of the font.
	Dictionary unsupported_coordinates;
	unsupported_coordinates[TextServer::name_to_tag("TEST")] = 123.0;
	font->set_variation_opentype(unsupported_coordinates);
	CHECK_EQ(get_primary_rid(font), default_rid);
#endif
}

TEST_CASE("[FontVariation] Weight axis changes text metrics") {
#ifdef MODULE_FREETYPE_ENABLED
	Ref<FontVariation> font = make_variable_font();
	const uint32_t weight_tag = TextServer::name_to_tag("wght");

	Dictionary thin_coordinates;
	thin_coordinates[weight_tag] = 100.0;
	font->set_variation_opentype(thin_coordinates);
	const Size2 thin_size = font->get_string_size("Hamburgefontsiv", HORIZONTAL_ALIGNMENT_LEFT, -1, 64);

	Dictionary black_coordinates;
	black_coordinates[weight_tag] = 900.0;
	font->set_variation_opentype(black_coordinates);
	const Size2 black_size = font->get_string_size("Hamburgefontsiv", HORIZONTAL_ALIGNMENT_LEFT, -1, 64);

	// Exercise shaping/metrics through two real instances of the variable axis.
	// A regression that stops applying variation coordinates would make these
	// widths identical even though the fixture has variable advance metrics.
	CHECK_NE(thin_size.x, black_size.x);
	CHECK_EQ(thin_size.y, black_size.y);
#endif
}

} // namespace TestFontVariation
