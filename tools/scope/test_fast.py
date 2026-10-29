import unittest

from tools.scope.fast import split_source


class SplitSourceTests(unittest.TestCase):
    def test_later_conditional_call_is_not_a_definition(self):
        definition = "int Initialize(void *p)\n{\n    return 0;\n}"
        text = definition + "\nint Create(void *p)\n{\n" \
            "    if (Initialize(p) < 0) {\n        return 0;\n    }\n" \
            "    return 1;\n}\n"
        prefix, suffix = split_source(text, ["Initialize"])
        self.assertEqual(prefix + suffix, definition)

    def test_braces_and_names_in_noncode_do_not_change_scope(self):
        prefix = 'asm("Initialize() {");\n/* } */\n'
        definition = "int Initialize(void)\n{\n" \
            '    const char *text = "}";\n' \
            "    char brace = '{'; // }\n    return brace;\n}"
        text = prefix + definition + "\nint Later(void) { return 1; }\n"
        before, suffix = split_source(text, ["Initialize"])
        self.assertEqual(before, prefix)
        self.assertEqual(suffix, definition)

    def test_call_without_definition_has_no_split(self):
        text = "int Create(void *p) {\n" \
            "    if (Initialize(p)) { return 0; }\n    return 1;\n}\n"
        self.assertIsNone(split_source(text, ["Initialize"]))


if __name__ == "__main__":
    unittest.main()
