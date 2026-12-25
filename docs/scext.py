"""The schooner passing over us in the outside view (his question 2026-12-25): a picture of her own."""


def apply(s, hu, sub):
    if hu:
        s = sub(s, 'kórházhajón fehér test zöld sávval és vörös keresztekkel. Mélyebben',
                'kórházhajón fehér test zöld sávval és vörös keresztekkel; a <b>szkúner</b> kicsi (30 m), sötét fatest íves fedélzetvonallal, a víz alatt hosszú tőkesúly és kormánylapát, csavar nélkül, fölötte orrárbocrúd, két árboc csúcsvitorlával és két orrvitorla, leleplezett csapdahajón a fedélzeti ágyú. A szkúnert csak 15,8 m-nél mélyebbről látod elhaladni: 2–3 m-es merülésével nem ér hozzád. Mélyebben')
        s = sub(s, '<figcaption>Felettünk elhaladó teherhajó (balra) és romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>',
                '<figcaption>Felettünk elhaladó teherhajó (balra) és romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>\n<figure><img src="img/extsc_hu.png" style="width:70%"><figcaption>Szkúner halad el felettünk, a hajónk 17 m mélyen: fatest, hosszú tőkesúly, csavar nélkül, fölötte a vitorlák alja.</figcaption></figure>')
    else:
        s = sub(s, 'a hospital ship a white hull with a green band and red crosses. When ',
                'a hospital ship a white hull with a green band and red crosses; the <b>schooner</b> is small (30 m), a dark wooden hull with a sweeping sheer, under water a long keel and rudder but no screw, above it a bowsprit, two masts with gaff sails and two jibs, and the deck gun on an unmasked Q-ship. You see a schooner pass only from deeper than 15.8 m: with her 2-3 m draught she cannot touch you. When ')
        s = sub(s, '<figcaption>A freighter (left) and a destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>',
                '<figcaption>A freighter (left) and a destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>\n<figure><img src="img/extsc_en.png" style="width:70%"><figcaption>A schooner passing over us, our boat at 17 m: wooden hull, long keel, no screw, the foot of her sails above.</figcaption></figure>')
    return s
