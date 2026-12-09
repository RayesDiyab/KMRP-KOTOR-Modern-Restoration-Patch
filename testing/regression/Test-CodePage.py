#!/usr/bin/env python3
"""The code page KMRP reads from a game's dialog.tlk (issue 122); no game required.

tools/kmrp_codepage.py is the reference and src/controller-native/K1CodePage.h the module's
copy. Each is given dialog.tlk files with text in every language a KOTOR translation is
in, or could be, each in its code page; both must name that code page. The header's letter
table must be the one the reference writes. Text no code page reads surely must be read as
none of them, by both. With --game, the installed game's dialog.tlk
is read too and both must agree on it.
"""
from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import kmrp_codepage as reference   # noqa: E402
from vcvars import vcvarsall        # noqa: E402

# A few sentences each, as a game's lines read: a capital at each start, names, questions.
SAMPLES = {
    'English': (1252, 0, "The Republic needs you. Where are you going? I'll meet you at the cantina in Anchorhead."),
    'French': (1252, 1, "Ça ne sera pas facile. Où est le vaisseau ? Les Siths ont été vaincus, mais à quel prix ? "
                        "Je dois réfléchir à ce que vous m'avez dit. Ce garçon est très âgé pour son âge, n'est-ce pas ? "
                        "Noël approche, et la forêt est pleine de bêtes. Ils sont déjà là-bas, près de l'épave."),
    'German': (1252, 2, "Ich weiß nicht, was du meinst. Die Größe der Flotte ist überwältigend. Wir müssen schnell "
                        "zurück zur Ebon Hawk. Hör mir zu: Für die Republik gibt es keine größere Gefahr. Später "
                        "werden wir sehen, ob du würdig bist. Öffne die Tür! Äußerst gefährlich."),
    'Italian': (1252, 3, "Perché non me l'hai detto? È così difficile capire la verità. Andrò là, ma solo se verrai "
                         "anche tu. Più tardi parleremo della città e del suo destino. Così sarà, finché vivrò."),
    'Spanish': (1252, 4, "¿Qué quieres de mí? ¡Señor, la nave está aquí! Después de la batalla, los Jedi están "
                         "débiles. Mañana iremos a la ciudad, aunque sea difícil. ¿Cuántos son? Árbol, Ángel, Ñandú."),
    'Polish': (1250, 5, "Zażółć gęślą jaźń. Gdzie jest statek? Musimy się spieszyć, zanim Sithowie nas znajdą. "
                        "Rycerze Jedi są słabi, ale nie poddadzą się. Źródło mocy leży głęboko. Żołnierze! Ślad prowadzi "
                        "na wschód. Łódź czeka przy brzegu, a ćma lata wokół światła."),
    'Polish, language 0': (1250, 0, "Zażółć gęślą jaźń. Gdzie jest statek? Musimy się spieszyć, zanim Sithowie nas "
                                    "znajdą. Rycerze Jedi są słabi, ale nie poddadzą się. Źródło mocy leży głęboko. "
                                    "Żołnierze! Ślad prowadzi na wschód. Łódź czeka przy brzegu."),
    'Czech': (1250, 0, "Příliš žluťoučký kůň úpěl ďábelské ódy. Kde je loď? Musíme spěchat, než nás Sithové najdou. "
                       "Rytíři Jedi jsou slabí, ale nevzdají se. Řekni mi pravdu. Čas běží. Šťastnou cestu! Ženy a děti."),
    'Slovak': (1250, 0, "Kde je loď? Musíme sa ponáhľať, kým nás Sithovia nájdu. Rytieri Jedi sú slabí, ale nevzdajú "
                        "sa. Ďakujem ti. Môžeš ísť. Ľudia čakajú pri bráne. Päť vojakov stojí pri dverách."),
    'Hungarian': (1250, 0, "Árvíztűrő tükörfúrógép. Hol van a hajó? Sietnünk kell, mielőtt a Sithek megtalálnak. "
                           "A Jedi lovagok gyengék, de nem adják fel. Öt katona áll az ajtó előtt. Ő a vezérünk. Üdvözöllek!"),
    'Croatian': (1250, 0, "Gdje je brod? Moramo požuriti prije nego što nas Sithi pronađu. Vitezovi Jedi su slabi, "
                          "ali neće odustati. Čekaj me ovdje. Đavo je u detaljima. Što želiš? Žene i djeca su sigurni. "
                          "Ćelija je zaključana."),
    'Romanian': (1250, 0, "Unde este nava? Trebuie să ne grăbim înainte ca Sith să ne găsească. Cavalerii Jedi sunt "
                          "slabi, dar nu vor renunţa. Aşteaptă-mă aici. Ştiu ce vrei. Ţara noastră este în pericol. "
                          "Îmi pare rău, dar aşa trebuie să fie."),
    'Russian': (1251, 0, "Съешь же ещё этих мягких французских булок, да выпей чаю. Где корабль? Мы должны спешить, "
                         "пока ситхи нас не нашли. Рыцари джедаев слабы, но они не сдадутся. Я помогу тебе. Это опасно. "
                         "Юноша, ты готов? Ёлки зелёные! Эй, ты!"),
    'Ukrainian': (1251, 0, "Де корабель? Ми повинні поспішати, поки сітхи нас не знайшли. Лицарі джедаїв слабкі, "
                           "але вони не здадуться. Їжак ґаздує в ящику. Єдиний шлях веде на схід. Я допоможу тобі."),
    'Bulgarian': (1251, 0, "Къде е корабът? Трябва да побързаме, преди ситите да ни намерят. Рицарите джедаи са слаби, "
                           "но няма да се предадат. Щастлив път! Юнакът чака. Ето го и него."),
    'Serbian': (1251, 0, "Где је брод? Морамо пожурити пре него што нас Сити пронађу. Витезови Џедаји су слаби, али "
                         "неће одустати. Чекај ме овде. Ђаво је у детаљима. Љубав и њива. Ћерка је ту."),
    'Greek': (1253, 0, "Ξεσκεπάζω την ψυχοφθόρα βδελυγμία. Πού είναι το σκάφος; Πρέπει να βιαστούμε πριν μας βρουν "
                       "οι Σιθ. Οι ιππότες Τζεντάι είναι αδύναμοι, αλλά δεν θα παραδοθούν. Άκουσέ με. Έλα εδώ! "
                       "Ήταν δύσκολο. Ίσως αύριο. Όλα θα πάνε καλά. Ώρα να φύγουμε."),
    'Turkish': (1254, 0, "Gemi nerede? Sith'ler bizi bulmadan önce acele etmeliyiz. Jedi şövalyeleri zayıf, ama "
                         "teslim olmayacaklar. Iğdır'dan geliyorum. İstanbul çok uzakta. Şimdi gitmeliyiz. Ölüm yok! "
                         "Çok güzel. Ağaçların arasında ışık var. Güneş doğuyor."),
    'Lithuanian': (1257, 0, "Kur yra laivas? Turime skubėti, kol sitai mūsų nerado. Džedajų riteriai silpni, bet jie "
                            "nepasiduos. Ąžuolėlis auga prie upės. Čia mano namai. Šiandien eisime į miestą. Ėjau "
                            "per lauką. Įeik! Ūkininkas laukia."),
    'Latvian': (1257, 0, "Kur ir kuģis? Mums jāsteidzas, pirms siti mūs atrod. Džedaju bruņinieki ir vāji, bet viņi "
                         "nepadosies. Ģērbonis un ķēniņš. Ļoti labi. Šodien iesim uz pilsētu. Ēdiens ir gatavs. Ņem to!"),
    'Korean': (0, 128, "안녕하세요"),
}
# Turkish as translations made for the game's own fonts write it: ı as í, İ as Í
# (kmrp_codepage._TR_STAND_INS, 2026-12-09). Every one of its letters is a Baltic letter in
# Windows-1257; read as that until that day.
SAMPLES['Turkish, dotless i written as i acute'] = (1254, 0, SAMPLES['Turkish'][2].replace('ı', 'í').replace('İ', 'Í'))
# The game's own translations under language 0 too, as a fan's edit of one could be: read
# from their letters, not their number.
for _name in ('French', 'German', 'Italian', 'Spanish'):
    SAMPLES[_name + ', language 0'] = (1252, 0, SAMPLES[_name][2])

# Text no code page reads surely: Cyrillic letters, in Windows-1251, each word ending in a Latin
# one, as no language is written. Windows-1250 scores best, at 88 letters in a hundred, under
# the floor of nine tenths (kmrp_codepage.SURE_TENTHS), so neither reads it as a code page and
# the game shows its own fonts. The floor's case: an Arabic translation's table of pre-shaped
# glyphs, which scored 73 in a hundred and was read as Cyrillic before it (issue 129's audit).
UNSURE = {
    'Cyrillic glued to Latin letters': (1251, 0, "Гдеq корабльz? Мыx должныk спешитьv, покаw ситхиj насf неy "
                                                 "нашлиb. Рыцариg джедаевh слабыd, ноp ониt неs сдадутсяr."),
}


def tlk(text: str, page: int, language: int) -> bytes:
    """A dialog.tlk with `text` in `page`, as many times as it takes to be a game's worth
    of letters; its header as the game's (TLK V3.0, language, count, where the text starts)."""
    body = (text.encode(f'cp{page}' if page else 'utf-8') + b'\0') * 20
    entries = b'\0' * 40
    return b'TLK V3.0' + language.to_bytes(4, 'little') + (1).to_bytes(4, 'little') + \
        (20 + len(entries)).to_bytes(4, 'little') + entries + body


def harness(out: Path) -> Path:
    vc = vcvarsall()
    exe = out / 'code-page.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/code_page_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--game', type=Path, help="a game folder whose dialog.tlk to read as well")
    args = parser.parse_args()
    failures = []

    def check(ok: bool, what: str) -> None:
        print(('ok    ' if ok else 'FAIL  ') + what)
        if not ok:
            failures.append(what)

    check(reference.header_current(), "K1CodePage.h's letter table is the one kmrp_codepage.py writes")
    # HD Font's Windows-1254 TXIs draw ı and İ where such Turkish writes í and Í
    # (build_hd_original_atlases.STAND_INS): each place the same cell as ı's and İ's own.
    fonts = sorted((ROOT / 'assets/hd-original-fonts/cp1254').glob('*.txi'))
    check(len(fonts) == 17, f'17 Windows-1254 TXIs (found {len(fonts)})')
    for txi in fonts:
        lines = txi.read_text(encoding='latin-1').splitlines()
        up = next(i for i, l in enumerate(lines) if l.startswith('upperleftcoords'))
        low = next(i for i, l in enumerate(lines) if l.startswith('lowerrightcoords'))
        cell = lambda byte: (lines[up + 1 + byte], lines[low + 1 + byte])
        check(cell(0xED) == cell(0xFD) and cell(0xCD) == cell(0xDD),
              f'{txi.name} in Windows-1254 draws the dotless i at 0xED and the dotted capital I at 0xCD')
    out = ROOT / 'build/code-page-check'
    out.mkdir(parents=True, exist_ok=True)
    files = {}
    for name, (page, language, text) in SAMPLES.items():
        path = out / (name.replace(' ', '_').replace(',', '') + '.tlk')
        path.write_bytes(tlk(text, page, language))
        files[name] = (path, page)
        check(reference.detect(path.read_bytes()) == page, f'the reference reads {name} as {page or "none of ours"}')
    for name, (encoding, language, text) in UNSURE.items():
        path = out / (name.replace(' ', '_') + '.tlk')
        path.write_bytes(tlk(text, encoding, language))
        files[name] = (path, 0)
        check(reference.detect(path.read_bytes()) == 0, f'the reference reads {name} as none of ours')
    if args.game:
        files['the game'] = (args.game / 'dialog.tlk', None)
    exe = harness(out)
    result = subprocess.run([str(exe)] + [str(p) for p, _ in files.values()], cwd=out, check=True,
                            capture_output=True, text=True)
    found = dict(zip(files, (int(v) for v in result.stdout.split())))
    for name, (path, page) in files.items():
        expected = reference.detect(path.read_bytes()) if page is None else page
        check(found.get(name) == expected, f'the module reads {name} as {expected or "none of ours"} (read {found.get(name)})')
    print(f'{len(failures)} failure(s)')
    return 1 if failures else 0


if __name__ == '__main__':
    raise SystemExit(main())
