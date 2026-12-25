"""Ships passing over us in the outside view (his wish 2026-12-25): every one with her own picture above the
water, the same as in the periscope and the ship book, at true scale; under the water her hull by type."""
import re

HU = ('<p>Minden felettünk elhaladó hajó <b>a saját képével</b> látszik, ugyanazzal, amit a periszkópban és a hajófelismerő könyvben (13. fejezet) látsz: teherhajó, tankhajó, olasz romboló, torpedónaszád, brit romboló, cirkáló, kórházhajó, szkúner, és a felszínen járó olasz vagy saját tengeralattjáró is (a lemerült olasz tengeralattjáró nem látszik). A nagy hajók kicsit a valódinál kisebbek, hogy kb. 20 m mélyről a kémény és az árbocok is beférjenek a képbe; az orruk a menetirányuk szerint áll, ferdén haladva rövidebbnek látszanak, a süllyedő hajó lassan elmerül. '
      'A víz alatt a hajóteste típus szerint: a gőzösöknél lemezsorok és illesztések, a vízvonalnál sötét sáv, oldalt a kölcsönhajlat-gerinc, hátul a kormánylapát és a forgó csavar, mögötte a sodorvíz. A <b>szkúner</b> fatestének hosszú tőkesúlya van és kormánylapátja, csavarja nincs; leleplezett csapdahajón a fedélzeti ágyú is látszik. '
      'A 160 m-en belüli hajók látszanak; 14 m-nél sekélyebben csak a 45 m-en belüliek.</p>')
EN = ('<p>Every ship passing over us shows <b>with her own picture</b>, the same one you see in the periscope and in the ship book (chapter 13): freighter, tanker, Italian destroyer, torpedo boat, British destroyer, cruiser, hospital ship, schooner, and an Italian or friendly submarine on the surface too (a submerged Italian submarine is not shown). Big ships are a little under true scale, so that funnel and masts fit into the picture from about 20 m down; their bow points by their course, passing at an angle they look shorter, and a sinking ship slowly goes down. '
      'Under the water her hull by type: on steamers the strakes and plate seams, a dark band at the waterline, the bilge keel along her side, the rudder and the turning screw aft with the wash behind it. The <b>schooner</b>\'s wooden hull has a long keel and a rudder but no screw; an unmasked Q-ship shows her deck gun too. '
      'Ships within 160 m show; shallower than 14 m only those within 45 m.</p>')

def apply(s, hu, sub):
    if hu:
        s, n = re.subn(r'<p>A hajó részletesen látszik:.*?</p>', lambda m: HU, s, count=1, flags=re.S)
        if not n: print('NOT FOUND scext hu')
        s = sub(s, '<figcaption>Felettünk elhaladó teherhajó (balra) és romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>',
                '<figcaption>Felettünk elhaladó teherhajó (balra) és olasz romboló (jobbra), a hajónk 19 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>\n<figure class="half"><img src="img/extsc_hu.png"> <img src="img/extsub_hu.png"><figcaption>Szkúner (balra) és felszínen járó olasz tengeralattjáró (jobbra) halad el felettünk: mindegyik a saját, a periszkópból ismert képével.</figcaption></figure>')
    else:
        s, n = re.subn(r'<p>The ship is drawn in detail:.*?</p>', lambda m: EN, s, count=1, flags=re.S)
        if not n: print('NOT FOUND scext en')
        s = sub(s, '<figcaption>A freighter (left) and a destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>',
                '<figcaption>A freighter (left) and an Italian destroyer (right) passing over us, our boat at 19 m; the depth scale on the right.</figcaption></figure>\n<figure class="half"><img src="img/extsc_en.png"> <img src="img/extsub_en.png"><figcaption>A schooner (left) and an Italian submarine on the surface (right) passing over us: each with her own picture, the one known from the periscope.</figcaption></figure>')
    return s
