"""D19AQ: the credits page's one list of names (src/ttk/credits_text.h)."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TTK = ROOT / 'src' / 'ttk'
STRING = r'"((?:[^"\\]|\\.)*)"'


def pages():
    """[(title, under, left lines, right lines or None)], as the compiler joins the strings."""
    text = (TTK / 'credits_text.h').read_text()
    body = text[text.index('constexpr Page pages[]={'):text.index('constexpr int page_count')]
    body = '\n'.join(line for line in body.splitlines() if not line.strip().startswith('//'))
    out = []
    piece = rf'((?:\s*{STRING})+|\s*nullptr)'
    for m in re.finditer(rf'\{{{STRING},\s*(?:{STRING}|nullptr),{piece},{piece}\}}', body):
        def column(raw):
            if 'nullptr' in raw and '"' not in raw:
                return None
            joined = ''.join(re.findall(STRING, raw)).replace('\\"', '"')
            assert joined.endswith('\\n'), 'a column ends its last line'
            return joined[:-2].split('\\n')
        out.append((m.group(1), m.group(2), column(m.group(3)), column(m.group(5))))
    return out


def number(name):
    text = (TTK / 'credits_text.h').read_text()
    return int(re.search(rf'\b{name}=(\d+)', text).group(1))


def plain(text):
    return re.sub(r'[^a-z0-9@]+', ' ', text.lower())


class CreditsPage(unittest.TestCase):
    def test_every_page_is_read(self):
        text = (TTK / 'credits_text.h').read_text()
        self.assertEqual(len(pages()), len(re.findall(r'^    \{"', text, re.M)))
        self.assertEqual([p[0] for p in pages()],
                         ['DUKE NUKEM: TIME TO KILL', 'THE 1998 TEAM', 'THE 1998 TEAM', 'GT INTERACTIVE, 1998',
                          'GT INTERACTIVE, 1998', 'LICENSES'])

    def test_letters_the_game_fonts_have(self):
        for title, under, left, right in pages():
            for line in [title, under or '', *left, *(right or [])]:
                self.assertRegex(line, r'^[*-]?[A-Z0-9 @_.,:\'"()&-]*$')

    def test_each_column_ends_above_the_page_number(self):
        limit = number('bottom') - 10
        for title, under, left, right in pages():
            for column in (left, right) if right else ():
                y, after_role = number('top_under' if under else 'top_plain'), True
                for line in column:
                    if line.startswith('*') and not after_role:
                        y += number('group_gap')
                    after_role = line.startswith('*')
                    y += number('role_step' if after_role else 'name_step')
                self.assertLessEqual(y, limit, f'{title}: {column[-1]}')

    def test_roles_have_names(self):
        for title, _, left, right in pages():
            for column in (left, right) if right else ():
                self.assertTrue(column[0].startswith('*'), title)
                self.assertFalse(column[-1].startswith('*'), title)

    def test_the_readme_credits_the_same_people(self):
        """README.md's Credits become the downloads' CREDITS.txt."""
        readme = (ROOT.parent / 'README.md').read_text()
        credits = plain(readme[readme.index('\n## Credits'):])
        first = pages()[0]
        for line in first[2] + first[3]:
            if line.startswith('*'):
                continue
            for name in re.split(r', | AND ', line):
                self.assertIn(plain(name).strip(), credits, f'{name} is on the credits page, not in README.md')

    def test_the_menu_line(self):
        menu = (TTK / 'game_menu.cpp').read_text()
        title = menu[menu.index('void build_list(Page p) {'):]
        title = title[:title.index('p==Page::Pause')]
        self.assertLess(title.index('"OPTIONS"'), title.index('"CREDITS"'))
        self.assertEqual(menu.count('"CREDITS",Act::Credits'), 1, 'the title only')


if __name__ == '__main__':
    unittest.main()
