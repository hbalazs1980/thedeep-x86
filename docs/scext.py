"""Ships passing over us in the outside view (his wish 2026-12-25): every one with her own picture above the
water, the same as in the periscope and the ship book, at true scale; under the water her hull by type."""
import re

HU = ('<p>Minden felettünk elhaladó hajó <b>a saját képével</b> látszik, ugyanazzal, amit a periszkópban és a hajófelismerő könyvben (13. fejezet) látsz: teherhajó, tankhajó, olasz romboló, torpedónaszád, brit romboló, cirkáló, kórházhajó és szkúner is. A lépték valódi (a jobb szélen a mélységskála): egy 140 m-es teherhajó szélesebb a képnél, ahogy elhalad, végigvonul előtted. Ferdén haladva rövidebbnek látszik. '
      'A víz alatt a hajóteste típus szerint: a gőzösöknél lemezsorok és illesztések, a vízvonalnál sötét sáv, oldalt a kölcsönhajlat-gerinc, hátul a kormánylapát és a forgó csavar, mögötte a sodorvíz; a merülés teherhajón, tankhajón, kórházhajón és cirkálón 5 m, rombolón 3,5 m, torpedónaszádon 3 m. '
      'A <b>szkúner</b> fatestének hosszú tőkesúlya van és kormánylapátja, csavarja nincs; leleplezett csapdahajón a fedélzeti ágyú is látszik. 15,8 m-nél sekélyebben csak a nekünk ütköző hajó látszik, ezért a 2–3 m-es merülésű szkúnert csak ennél mélyebbről látod elhaladni. Mélyebben a felépítmény teteje kicsúszik a kép tetején, mert a lépték valódi.</p>')
EN = ('<p>Every ship passing over us shows <b>with her own picture</b>, the same one you see in the periscope and in the ship book (chapter 13): freighter, tanker, Italian destroyer, torpedo boat, British destroyer, cruiser, hospital ship and schooner alike. The scale is true (the depth scale on the right): a 140 m freighter is wider than the picture and moves past you as she goes by. Passing at an angle she looks shorter. '
      'Under the water her hull by type: on steamers the strakes and plate seams, a dark band at the waterline, the bilge keel along her side, the rudder and the turning screw aft with the wash behind it; the draught is 5 m on freighters, tankers, the hospital ship and the cruiser, 3.5 m on destroyers, 3 m on the torpedo boat. '
      'The <b>schooner</b>\'s wooden hull has a long keel and a rudder but no screw; an unmasked Q-ship shows her deck gun too. Shallower than 15.8 m only a ship hitting us shows, so with her 2-3 m draught you see a schooner pass only from deeper than that. When you are deeper the top of the superstructure goes out of the top of the picture, as the scale is true.</p>')


def apply(s, hu, sub):
    if hu:
        s, n = re.subn(r'<p>A hajó részletesen látszik:.*?</p>', lambda m: HU, s, count=1, flags=re.S)
        if not n: print('NOT FOUND scext hu')
        s = sub(s, '<figcaption>Felettünk elhaladó teherhajó (balra) és romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>',
                '<figcaption>Felettünk elhaladó teherhajó (balra) és olasz romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>\n<figure class="half"><img src="img/extsc_hu.png"> <img src="img/exthosp_hu.png"><figcaption>Szkúner (balra) és kórházhajó (jobbra) halad el felettünk: mindegyik a saját, a periszkópból ismert képével.</figcaption></figure>')
    else:
        s, n = re.subn(r'<p>The ship is drawn in detail:.*?</p>', lambda m: EN, s, count=1, flags=re.S)
        if not n: print('NOT FOUND scext en')
        s = sub(s, '<figcaption>A freighter (left) and a destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>',
                '<figcaption>A freighter (left) and an Italian destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>\n<figure class="half"><img src="img/extsc_en.png"> <img src="img/exthosp_en.png"><figcaption>A schooner (left) and a hospital ship (right) passing over us: each with her own picture, the one known from the periscope.</figcaption></figure>')
    return s
