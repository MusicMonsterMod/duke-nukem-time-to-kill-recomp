"""D69: the repository's text is US English (scripts/ci/check_spelling.py)."""
import sys
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / 'scripts/ci'))
import check_spelling as cs  # noqa: E402


def words(path, text):
    return [f.split(': ', 1)[1] for f in cs.check_text(path, text)]


class UsSpelling(unittest.TestCase):
    def test_word_forms(self):
        for british, us in [('colour', 'color'), ('Colours', 'Colors'), ('COLOURED', 'COLORED'),
                            ('recoloured', 'recolored'), ('centre', 'center'), ('centred', 'centered'),
                            ('behaviour', 'behavior'), ('grey', 'gray'), ('cancelled', 'canceled'),
                            ('travelling', 'traveling'), ('normalise', 'normalize'),
                            ('organisation', 'organization'), ('analysed', 'analyzed'),
                            ('catalogue', 'catalog'), ('manoeuvre', 'maneuver'), ('fulfil', 'fulfill')]:
            self.assertEqual(cs.us_spelling(british), us, british)

    def test_us_words_pass(self):
        for word in ('color', 'cancellation', 'analyses', 'emphasis', 'advertise', 'surprise',
                     'exercise', 'promise', 'otherwise', 'realism', 'specialist', 'model', 'level'):
            self.assertEqual(cs.us_spelling(word), word, word)

    def test_markdown_prose_only(self):
        text = ('The colour of the lamp.\n'
                '`jewel colour` in code, [link](notes/501-family-jewel-colours.md#colours)\n'
                '```\ncentre in a fence\n```\n'
                'See https://example.com/choosing-colour/ and recomp/src/ttk/jewel_colours.inc\n'
                'Health/armour and resize/maximise are prose.\n')
        self.assertEqual(words('doc.md', text),
                         ['colour -> color', 'armour -> armor', 'maximise -> maximize'])

    def test_code_comments_and_strings_only(self):
        text = ('// the bulb colour\n'
                'int colour = 0; uint32_t KeycardRecolour; const char* e = "DNTTK_JEWEL_COLOURS";\n'
                'say("Travelling to %ld");\n'
                "char c = 'x'; int n = 1'000;\n")
        self.assertEqual(words('a.cpp', text),
                         ['colour -> color', 'Travelling -> Traveling'])
        self.assertEqual(words('a.py', '# grey ramp\ncolour = 1\nprint("cancelled")\n'),
                         ['grey -> gray', 'cancelled -> canceled'])

    def test_patch_added_lines_only(self):
        text = ('--- a/x.c\n+++ b/x.c\n'
                ' /* upstream colour */\n'
                '-/* old centre */\n'
                '+/* new centre */\n')
        self.assertEqual(words('p.patch', text), ['centre -> center'])

    def test_allowlist(self):
        allow = ({'whole.md'}, [('keep.md', 'STICK CENTRE')], {'Theatrecrafts'})
        self.assertEqual(cs.check_text('whole.md', 'colour', allow), [])
        self.assertEqual(cs.check_text('keep.md', 'STICK CENTRE DEADZONE\n', allow), [])
        self.assertEqual(cs.check_text('x.md', 'Theatrecrafts says\n', allow), [])

    def test_repository_is_us_english(self):
        self.assertEqual(cs.check_repository(), [])


if __name__ == '__main__':
    unittest.main()
