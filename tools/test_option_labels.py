"""Every OPTIONS row label, in all four languages, must fit the bottom-screen label buffer (PT_OPT_LABEL_LEN bytes
including the terminating NUL, so UTF-8 labels have at most PT_OPT_LABEL_LEN - 1 bytes) and be written in sentence case."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / '3ds_port/src/3ds_poketouch_options.c').read_text(encoding='utf-8')
HDR = (ROOT / '3ds_port/include/3ds_poketouch.h').read_text(encoding='utf-8')
LIMIT = int(re.search(r'#define PT_OPT_LABEL_LEN (\d+)', HDR).group(1)) - 1
LIT = r'"(?:[^"\\]|\\.)*"'
STR = '((?:' + LIT + r'\s*)+)'
# CTR_TR takes three languages, and a fourth when the string was translated for French too.
ROW = re.compile(r'^\s*\{CTR_TR\(' + STR + r',\s*' + STR + r',\s*' + STR + r'(?:,\s*' + STR + r')?\)', re.M)
LANGS = ('en', 'es', 'de', 'fr')
BS = chr(92)


def decode(lits):
    lit = ''.join(m[1:-1] for m in re.findall(LIT, lits))
    out = bytearray()
    i = 0
    while i < len(lit):
        if lit[i] == BS and lit[i + 1] == 'x':
            out.append(int(lit[i + 2:i + 4], 16))
            i += 4
        else:
            out += lit[i].encode('utf-8')
            i += 1
    return bytes(out).decode('utf-8')


class OptionLabels(unittest.TestCase):
    def test_labels_fit(self):
        rows = ROW.findall(SRC)
        self.assertGreaterEqual(len(rows), 28)
        labels = {decode(names[0]) for names in rows}
        for label in ('Wild Pokémon', 'Wild display', 'Aggressive'):      # the Wilds page: three rows in all three languages
            self.assertIn(label, labels)
        self.assertNotIn('Visible wilds', labels)
        for names in rows:
            for lang, lit in zip(LANGS, names):
                label = decode(lit)
                self.assertLessEqual(len(label.encode('utf-8')), LIMIT, f'{lang}: "{label}" is cut at {LIMIT} bytes')

    def test_sentence_case(self):
        for names in ROW.findall(SRC):
            label = decode(names[0])
            self.assertFalse(label.isupper() and len(label) > 3, label)


class EveryLanguage(unittest.TestCase):
    """CTR_TR falls back to English without a word when a language is missing, so a missing one is caught here."""

    def test_each_string_has_the_four_languages(self):
        call = re.compile(r'CTR_TR\(\s*' + STR + r'((?:,\s*' + STR + r')*)\)')
        seen = 0
        for path in sorted((ROOT / '3ds_port').glob('src/*.[ch]')) + sorted((ROOT / '3ds_port').glob('include/*.h')):
            if path.name == '3ds_lang.h':
                continue
            for m in call.finditer(path.read_text(encoding='utf-8')):
                seen += 1
                words = re.findall(r',\s*' + STR, m.group(2))
                self.assertEqual(len(words), 3, f'{path.name}: "{decode(m.group(1))}" needs es, de and fr')
        self.assertGreater(seen, 400)

    def test_bottom_strip_lines_fit(self):
        table = (ROOT / '3ds_port/src/3ds_bottom_tr.h').read_text(encoding='utf-8')
        room = int(re.search(r'#define PT_BAR_LEN (\d+)', HDR).group(1)) - 1
        for lits in re.findall(STR + r'\s*[,}]', table):
            line = decode(lits)
            self.assertLessEqual(len(line.encode('utf-8')), room, f'"{line}" is cut at {room} bytes')


if __name__ == '__main__':
    unittest.main()
