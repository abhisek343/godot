/**************************************************************************/
/*  test_node_unique_path.cpp                                             */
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

TEST_FORCE_LINK(test_node_unique_path)

#include "scene/main/node.h"

namespace TestNodeUniquePath {

TEST_CASE("[SceneTree][Node] get_path_to uses unique names owned by the source node") {
	Node *root = memnew(Node);
	root->set_name("A");

	Node *branch = memnew(Node);
	branch->set_name("B1");
	root->add_child(branch);
	branch->set_owner(root);

	Node *sibling = memnew(Node);
	sibling->set_name("B2");
	root->add_child(sibling);
	sibling->set_owner(root);

	Node *unique = memnew(Node);
	unique->set_name("C");
	branch->add_child(unique);
	unique->set_owner(root);
	unique->set_unique_name_in_owner(true);

	CHECK_EQ(root->get_path_to(unique, true), NodePath("%C"));
	CHECK_EQ(branch->get_path_to(unique, true), NodePath("%C"));
	CHECK_EQ(sibling->get_path_to(unique, true), NodePath("%C"));
	CHECK_EQ(root->get_node_or_null(root->get_path_to(unique, true)), unique);

	memdelete(root);
}

} // namespace TestNodeUniquePath
