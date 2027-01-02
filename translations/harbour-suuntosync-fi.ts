<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="fi_FI">
<context>
    <name>AccountsPage</name>
    <message>
        <source>Accounts</source>
        <translation>Tilit</translation>
    </message>
    <message>
        <source>Suunto</source>
        <translation>Suunto</translation>
    </message>
    <message>
        <source>Not signed in. The app works without an account - signing in adds cloud workouts and lets you upload.</source>
        <translation>Ei kirjautunut. Sovellus toimii ilman tiliä – kirjautuminen tuo pilviharjoitukset ja mahdollistaa lähetyksen.</translation>
    </message>
    <message>
        <source>Sign out</source>
        <translation>Kirjaudu ulos</translation>
    </message>
    <message>
        <source>Sign in</source>
        <translation>Kirjaudu</translation>
    </message>
    <message>
        <source>A normal sync asks the cloud only for what is new or changed, including workouts edited elsewhere. Fetch everything again only if this phone&apos;s copy looks wrong.</source>
        <translation>Tavallinen synkronointi hakee pilvestä vain uudet ja muuttuneet, myös muualla muokatut harjoitukset. Hae kaikki uudelleen vain jos tämän puhelimen kopio näyttää väärältä.</translation>
    </message>
    <message>
        <source>Fetching…</source>
        <translation>Haetaan…</translation>
    </message>
    <message>
        <source>Fetch all workouts again</source>
        <translation>Hae kaikki harjoitukset uudelleen</translation>
    </message>
    <message>
        <source>Endurain</source>
        <translation>Endurain</translation>
    </message>
    <message>
        <source>Your own Endurain server. Signing in lets the app send your workouts to it as FIT files.</source>
        <translation>Oma Endurain-palvelimesi. Kirjautumisen jälkeen sovellus voi lähettää harjoituksesi sinne FIT-tiedostoina.</translation>
    </message>
    <message>
        <source>Server address</source>
        <translation>Palvelimen osoite</translation>
    </message>
    <message>
        <source>This address uses http://, so your password and session are sent without encryption. Use https:// unless the server is on a network you trust.</source>
        <translation>Osoite käyttää http://-yhteyttä, joten salasanasi ja istuntosi lähetetään salaamattomina. Käytä https://-osoitetta, ellei palvelin ole luotettavassa verkossa.</translation>
    </message>
    <message>
        <source>endurain.example.com</source>
        <translation>endurain.example.com</translation>
    </message>
    <message>
        <source>User name</source>
        <translation>Käyttäjätunnus</translation>
    </message>
    <message>
        <source>Password</source>
        <translation>Salasana</translation>
    </message>
    <message>
        <source>Code from your authenticator app</source>
        <translation>Todennussovelluksen koodi</translation>
    </message>
    <message>
        <source>Send the code</source>
        <translation>Lähetä koodi</translation>
    </message>
    <message>
        <source>%1 on %2</source>
        <translation>%1 palvelimella %2</translation>
    </message>
    <message>
        <source>Sends watch workouts to Endurain during &quot;Sync everything&quot; and from the cover, and after every watch sync. What is already on the phone when you switch this on is not sent unless you choose to send it.</source>
        <translation>Lähettää kellon harjoitukset Enduraiin toiminnoissa &quot;Synkronoi kaikki&quot; ja kannesta sekä jokaisen kellosynkronoinnin jälkeen. Se, mitä puhelimessa jo on tämän kytkemisen hetkellä, ei lähde, ellet erikseen valitse sen lähettämistä.</translation>
    </message>
    <message>
        <source>%1 workouts are waiting to be sent.</source>
        <translation>%1 harjoitusta odottaa lähetystä.</translation>
    </message>
    <message>
        <source>Nothing is waiting to be sent.</source>
        <translation>Mikään ei odota lähetystä.</translation>
    </message>
    <message>
        <source>Sending…</source>
        <translation>Lähetetään…</translation>
    </message>
    <message>
        <source>Send them now</source>
        <translation>Lähetä ne nyt</translation>
    </message>
    <message>
        <source>Send the %1 older workouts too</source>
        <translation>Lähetä myös %1 vanhempaa harjoitusta</translation>
    </message>
    <message>
        <source>Send workouts automatically</source>
        <translation>Lähetä harjoitukset automaattisesti</translation>
    </message>
    <message>
        <source>Sends watch workouts to the Suunto cloud during &quot;Sync everything&quot; and from the cover, and uploads new ones after every watch sync, without asking. Off: nothing is sent unless you send it.</source>
        <translation>Lähettää kellon harjoitukset Suunto-pilveen toiminnolla ”Synkronoi kaikki” ja kannesta sekä lähettää uudet jokaisen kellosynkronoinnin jälkeen kysymättä. Pois päältä: mitään ei lähetetä, ellet itse lähetä.</translation>
    </message>
    <message>
        <source>Send health data automatically</source>
        <translation>Lähetä terveystiedot automaattisesti</translation>
    </message>
    <message>
        <source>Sends the sleep, recovery and steps read from the watch to the Suunto cloud during &quot;Sync everything&quot; and after every health sync.</source>
        <translation>Lähettää kellosta luetun unen, palautumisen ja askeleet Suunto-pilveen toiminnolla ”Synkronoi kaikki” ja jokaisen terveystietojen synkronoinnin jälkeen.</translation>
    </message>
    <message>
        <source>Writes your nights and daily step counts from the last two weeks into Endurain&apos;s sleep and steps records, during &quot;Sync everything&quot; and after every health sync. A record for a date that differs replaces the one Endurain has. Recovery and stress have no place in Endurain.</source>
        <translation>Kirjoittaa viimeisen kahden viikon yöunet ja päivittäiset askelmäärät Endurainin uni- ja askeltietoihin toiminnolla ”Synkronoi kaikki” ja jokaisen terveystietojen synkronoinnin jälkeen. Jos päivän tieto eroaa, se korvaa Endurainissa olevan. Palautumiselle ja stressille ei ole paikkaa Endurainissa.</translation>
    </message>
    <message>
        <source>Send all health data now</source>
        <translation>Lähetä kaikki terveystiedot nyt</translation>
    </message>
</context>
<context>
    <name>AppController</name>
    <message>
        <source>Failed to open database: %1</source>
        <translation>Tietokannan avaaminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to load account: %1</source>
        <translation>Tilin lataaminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to load paired watch: %1</source>
        <translation>Paritetun kellon lataaminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to open secure storage: %1</source>
        <translation>Suojatun säilön avaaminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not connect to watch: %1</source>
        <translation>Kelloon ei saatu yhteyttä: %1</translation>
    </message>
    <message>
        <source>Failed to save paired watch: %1</source>
        <translation>Paritetun kellon tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not read the remembered watches: %1</source>
        <translation>Muistettujen kellojen lukeminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>That watch is not remembered any more - pair it again.</source>
        <translation>Tuota kelloa ei enää muisteta - parita se uudelleen.</translation>
    </message>
    <message>
        <source>Failed to forget watch: %1</source>
        <translation>Kellon unohtaminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>A test request is already in flight</source>
        <translation>Testipyyntö on jo menossa</translation>
    </message>
    <message>
        <source>Plugin list read failed: %1</source>
        <translation>Liitännäislistan luku epäonnistui: %1</translation>
    </message>
    <message>
        <source>Plugin list returned %1 bytes that decoded to nothing</source>
        <translation>Liitännäislista palautti %1 tavua joista ei purkautunut mitään</translation>
    </message>
    <message>
        <source>OK - %1 plugins: %2</source>
        <translation>OK – %1 liitännäistä: %2</translation>
    </message>
    <message>
        <source>Capabilities read failed: %1</source>
        <translation>Kyvykkyyksien luku epäonnistui: %1</translation>
    </message>
    <message>
        <source>No feat_simvariant_ in the watch&apos;s %1 capabilities</source>
        <translation>Kellon %1 kyvykkyydessä ei ole feat_simvariant_-merkintää</translation>
    </message>
    <message>
        <source>Could not read the session key: %1</source>
        <translation>Istuntoavainta ei voitu lukea: %1</translation>
    </message>
    <message>
        <source>Download of %1 failed: %2</source>
        <translation>Kohteen %1 lataus epäonnistui: %2</translation>
    </message>
    <message>
        <source>OK - %1 is %2 bytes (capture had 17784)</source>
        <translation>OK – %1 on %2 tavua (kaappauksessa 17784)</translation>
    </message>
    <message>
        <source>Library listing failed: %1</source>
        <translation>Kirjaston listaus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not ask the watch where plugins go: %1</source>
        <translation>Kellolta ei saatu liitännäisten sijaintia: %1</translation>
    </message>
    <message>
        <source>Deleted %1, but listing failed: %2</source>
        <translation>Poistettiin %1, mutta listaus epäonnistui: %2</translation>
    </message>
    <message>
        <source>The watch accepted the delete but zzaeroen.fea is still listed</source>
        <translation>Kello hyväksyi poiston mutta zzaeroen.fea on edelleen listalla</translation>
    </message>
    <message>
        <source>zzaeroen.fea is gone. Now install it again and list the directory.</source>
        <translation>zzaeroen.fea on poissa. Asenna se nyt uudelleen ja listaa hakemisto.</translation>
    </message>
    <message>
        <source>No listing in the watch&apos;s %1-byte reply</source>
        <translation>Kellon %1 tavun vastauksessa ei ole listausta</translation>
    </message>
    <message>
        <source>The watch returned an empty listing for %1</source>
        <translation>Kello palautti tyhjän listauksen polulle %1</translation>
    </message>
    <message>
        <source>%1 is not in the library</source>
        <translation>%1 ei ole kirjastossa</translation>
    </message>
    <message>
        <source>Install of %1 failed: %2</source>
        <translation>Kohteen %1 asennus epäonnistui: %2</translation>
    </message>
    <message>
        <source>Installed %1 (%2, %3 bytes). Run the plugin list to check the watch agrees.</source>
        <translation>Asennettu %1 (%2, %3 tavua). Aja liitännäislista varmistaaksesi että kello on samaa mieltä.</translation>
    </message>
    <message>
        <source>OK - library %1 (%2 watch faces), %3 on the watch, %4 installed the watch knows that the library does not. Not on the watch: %5</source>
        <translation>OK – kirjastossa %1 (%2 kellotaulua), kellossa %3, kellon tuntemia joita kirjasto ei tunne %4. Ei kellossa: %5</translation>
    </message>
    <message>
        <source>none</source>
        <translation>ei mitään</translation>
    </message>
    <message>
        <source>Capabilities read returned %1 bytes that decoded to nothing</source>
        <translation>Kyvykkyyksien luku palautti %1 tavua joista ei purkautunut mitään</translation>
    </message>
    <message>
        <source>OK - %1 capabilities, %2 bytes: %3</source>
        <translation>OK – %1 kyvykkyyttä, %2 tavua: %3</translation>
    </message>
    <message>
        <source>Request failed: %1</source>
        <translation>Pyyntö epäonnistui: %1</translation>
    </message>
    <message>
        <source>OK - type=0x%1 requestId=%2 body=%3 bytes</source>
        <translation>OK – tyyppi=0x%1 pyyntö=%2 runko=%3 tavua</translation>
    </message>
    <message>
        <source>A logbook fetch is already in flight</source>
        <translation>Harjoitushaku on jo menossa</translation>
    </message>
    <message>
        <source>A watch sync is already in progress</source>
        <translation>Kellon synkronointi on jo käynnissä</translation>
    </message>
    <message>
        <source>Fetch failed: %1</source>
        <translation>Haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>Decoded OK but failed to save: %1</source>
        <translation>Purku onnistui mutta tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>OK - saved. %1 bytes compressed, activity=%2 duration=%3s distance=%4m maxSpeed=%5m/s avgHR=%6 maxHR=%7 steps=%8</source>
        <translation>OK – tallennettu. %1 tavua pakattuna, laji=%2 kesto=%3 s matka=%4 m huippunopeus=%5 m/s keskisyke=%6 maksimisyke=%7 askeleet=%8</translation>
    </message>
    <message>
        <source>Fetched %1 bytes but decoding failed: %2</source>
        <translation>Haettiin %1 tavua mutta purku epäonnistui: %2</translation>
    </message>
    <message>
        <source>/Entries fetch failed: %1</source>
        <translation>/Entries-haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>OK - %1 entries: %2</source>
        <translation>OK – %1 merkintää: %2</translation>
    </message>
    <message>
        <source>Another fetch is already in progress</source>
        <translation>Toinen haku on jo käynnissä</translation>
    </message>
    <message>
        <source>Descriptors fetch failed: %1</source>
        <translation>Kenttätaulun haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>Descriptors: %1 bytes, %2 field paths, saved as %3</source>
        <translation>Kenttätaulu: %1 tavua, %2 kenttäpolkua, tallennettu nimellä %3</translation>
    </message>
    <message>
        <source>The watch took the notification, with the text trimmed to fit</source>
        <translation>Kello otti ilmoituksen vastaan, teksti lyhennettiin mahtumaan</translation>
    </message>
    <message>
        <source>The watch took the notification</source>
        <translation>Kello otti ilmoituksen vastaan</translation>
    </message>
    <message>
        <source>Nothing has been sent from here yet</source>
        <translation>Täältä ei ole vielä lähetetty mitään</translation>
    </message>
    <message>
        <source>The watch removed it</source>
        <translation>Kello poisti sen</translation>
    </message>
    <message>
        <source>the watch answered with %1 bytes</source>
        <translation>kello vastasi %1 tavulla</translation>
    </message>
    <message>
        <source>The watch will accept notifications now</source>
        <translation>Kello ottaa ilmoitukset vastaan nyt</translation>
    </message>
    <message>
        <source>The watch will ignore notifications now</source>
        <translation>Kello ohittaa ilmoitukset nyt</translation>
    </message>
    <message>
        <source>%1
%2</source>
        <translation>%1
%2</translation>
    </message>
    <message>
        <source>%1
exists - %2 bytes
%3
&quot;%4&quot;</source>
        <translation>%1
löytyy - %2 tavua
%3
&quot;%4&quot;</translation>
    </message>
    <message>
        <source>Something else is using the watch connection.</source>
        <translation>Jokin muu käyttää kelloyhteyttä.</translation>
    </message>
    <message>
        <source>Could not ask the watch which GPS data it wants: %1</source>
        <translation>Kellolta ei saatu kysyttyä, mitä GPS-dataa se haluaa: %1</translation>
    </message>
    <message>
        <source>The watch&apos;s GPS format answer was unreadable.</source>
        <translation>Kellon vastaus GPS-muodosta ei ollut luettavissa.</translation>
    </message>
    <message>
        <source>Could not download GPS data: %1</source>
        <translation>GPS-datan lataus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Sending %1 kB of GPS data to the watch…</source>
        <translation>Lähetetään %1 kt GPS-dataa kelloon…</translation>
    </message>
    <message>
        <source>GPS data updated - the watch reports %1, after %2 s of processing.</source>
        <translation>GPS-data päivitetty - kello ilmoittaa %1, %2 s käsittelyn jälkeen.</translation>
    </message>
    <message>
        <source>GPS data updated - the watch now reports %1.</source>
        <translation>GPS-data päivitetty - kello ilmoittaa nyt %1.</translation>
    </message>
    <message>
        <source>GPS data sent (format %1) and accepted, but the watch still reports no date after %2 minutes. Check it again later - older watches take a while.</source>
        <translation>GPS-data lähetetty (muoto %1) ja hyväksytty, mutta kello ei vieläkään ilmoita päivämäärää %2 minuutin jälkeen. Tarkista myöhemmin uudelleen - vanhemmilla kelloilla kestää.</translation>
    </message>
    <message>
        <source>No timeline file is known for %1.</source>
        <translation>Kohteelle %1 ei tunneta aikajanatiedostoa.</translation>
    </message>
    <message>
        <source>%1 (%2): %3</source>
        <translation>%1 (%2): %3</translation>
    </message>
    <message>
        <source>%1: %2 bytes
%3
&quot;%4&quot;</source>
        <translation>%1: %2 tavua
%3
&quot;%4&quot;</translation>
    </message>
    <message>
        <source>/Activity/TrendData rejected every cursor encoding tried. The parameter is shaped differently than assumed.</source>
        <translation>/Activity/TrendData hylkäsi kaikki kokeillut kursorimuodot. Parametri on erimuotoinen kuin oletettiin.</translation>
    </message>
    <message>
        <source>/Activity/TrendData accepted %1 (cursor %2)
%3 bytes, status %4, saved as trenddata.bin
%5</source>
        <translation>/Activity/TrendData hyväksyi %1 (kursori %2)
%3 tavua, tila %4, tallennettu nimellä trenddata.bin
%5</translation>
    </message>
    <message>
        <source>Cloud login failed: %1</source>
        <translation>Pilveen kirjautuminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to store login session: %1</source>
        <translation>Istunnon tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to save account: %1</source>
        <translation>Tilin tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to clear account: %1</source>
        <translation>Tilin tyhjennys epäonnistui: %1</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud first.</source>
        <translation>Kirjaudu ensin Suunto-tilille.</translation>
    </message>
    <message>
        <source>Synced %1 health entries (%2)</source>
        <translation>Synkronoitiin %1 terveysmerkintää (%2)</translation>
    </message>
    <message>
        <source>%1: %2</source>
        <translation>%1: %2</translation>
    </message>
    <message>
        <source>That workout cannot be deleted here.</source>
        <translation>Tuota harjoitusta ei voi poistaa täältä.</translation>
    </message>
    <message>
        <source>Could not delete the workout: %1</source>
        <translation>Harjoituksen poisto epäonnistui: %1</translation>
    </message>
    <message>
        <source>An upload is already in progress.</source>
        <translation>Lähetys on jo käynnissä.</translation>
    </message>
    <message>
        <source>Nothing to upload - every watch workout is already in the cloud.</source>
        <translation>Ei lähetettävää – kaikki kellon harjoitukset ovat jo pilvessä.</translation>
    </message>
    <message>
        <source>Uploaded %1 workouts to Suunto.</source>
        <translation>Lähetettiin %1 harjoitusta Suuntoon.</translation>
    </message>
    <message>
        <source>Uploaded %1 of %2 workouts. Failed: %3</source>
        <translation>Lähetettiin %1/%2 harjoitusta. Epäonnistui: %3</translation>
    </message>
    <message>
        <source>%1: nothing to build an upload from</source>
        <translation>%1: ei aineistoa lähetyksen rakentamiseen</translation>
    </message>
    <message>
        <source>Nothing to upload - sync this workout from the watch first.</source>
        <translation>Ei lähetettävää – synkronoi harjoitus ensin kellosta.</translation>
    </message>
    <message>
        <source>Already uploaded.</source>
        <translation>Jo lähetetty.</translation>
    </message>
    <message>
        <source>Could not read the stored session: %1</source>
        <translation>Tallennettua istuntoa ei voitu lukea: %1</translation>
    </message>
    <message>
        <source>Uploaded to Suunto</source>
        <translation>Lähetetty Suuntoon</translation>
    </message>
    <message>
        <source>The watch did not answer.</source>
        <translation>Kello ei vastannut.</translation>
    </message>
    <message>
        <source>Connect the watch first.</source>
        <translation>Yhdistä kello ensin.</translation>
    </message>
    <message>
        <source>A sync is already in progress.</source>
        <translation>Synkronointi on jo käynnissä.</translation>
    </message>
    <message>
        <source>Could not read sleep from the watch: %1</source>
        <translation>Unta ei voitu lukea kellosta: %1</translation>
    </message>
    <message>
        <source>The watch returned %1 bytes but no readable nights.</source>
        <translation>Kello palautti %1 tavua mutta ei luettavia öitä.</translation>
    </message>
    <message>
        <source>Could not save sleep data: %1</source>
        <translation>Unidatan tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Sleep synced. Recovery failed: %1</source>
        <translation>Uni synkronoitu. Palautuminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not save recovery data: %1</source>
        <translation>Palautumisdatan tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Sleep and recovery synced. Daily activity failed: %1</source>
        <translation>Uni ja palautuminen synkronoitu. Päivittäinen aktiivisuus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not save activity data: %1</source>
        <translation>Aktiivisuusdatan tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Nothing to upload - everything the watch gave us is already in the cloud.</source>
        <translation>Ei lähetettävää – kaikki kellosta saatu on jo pilvessä.</translation>
    </message>
    <message>
        <source>Uploaded %1 entries (%2)</source>
        <translation>Lähetettiin %1 merkintää (%2)</translation>
    </message>
    <message>
        <source>Uploaded %1 health entries to Suunto.</source>
        <translation>Lähetettiin %1 terveysmerkintää Suuntoon.</translation>
    </message>
    <message>
        <source>Could not open %1: %2</source>
        <translation>Tiedoston %1 avaaminen epäonnistui: %2</translation>
    </message>
    <message>
        <source>%1 is not a readable FIT activity: %2</source>
        <translation>%1 ei ole luettava FIT-harjoitus: %2</translation>
    </message>
    <message>
        <source>%1 carries no start time, so it cannot be filed.</source>
        <translation>%1 ei sisällä aloitusaikaa, joten sitä ei voi kirjata.</translation>
    </message>
    <message>
        <source>Could not save the imported workout: %1</source>
        <translation>Tuodun harjoituksen tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Imported %1: %2 km, %3 samples</source>
        <translation>Tuotu %1: %2 km, %3 näytettä</translation>
    </message>
    <message>
        <source>This workout&apos;s stored data decoded to nothing, so there is no FIT file to write.</source>
        <translation>Tämän harjoituksen tallennettu data purkautui tyhjäksi, joten FIT-tiedostoa ei voi kirjoittaa.</translation>
    </message>
    <message>
        <source>There is no FIT file stored for this workout.</source>
        <translation>Tälle harjoitukselle ei ole tallennettua FIT-tiedostoa.</translation>
    </message>
    <message>
        <source>The cloud would not export this as FIT: %1</source>
        <translation>Pilvi ei suostunut viemään tätä FIT:nä: %1</translation>
    </message>
    <message>
        <source>The cloud sent %1 bytes that are not a readable activity: %2</source>
        <translation>Pilvi lähetti %1 tavua joka ei ole luettava harjoitus: %2</translation>
    </message>
    <message>
        <source>The cloud&apos;s own FIT: %1 samples, %2 laps, %3 km</source>
        <translation>Pilven oma FIT: %1 näytettä, %2 kierrosta, %3 km</translation>
    </message>
    <message>
        <source>Nothing to export: this workout has no stored sources.</source>
        <translation>Ei vietävää: tällä harjoituksella ei ole tallennettuja lähteitä.</translation>
    </message>
    <message>
        <source>Could not create %1</source>
        <translation>Hakemiston %1 luominen epäonnistui</translation>
    </message>
    <message>
        <source>Workout</source>
        <translation>Harjoitus</translation>
    </message>
    <message>
        <source>Could not write %1: %2</source>
        <translation>Tiedoston %1 kirjoittaminen epäonnistui: %2</translation>
    </message>
    <message>
        <source>Only %1 of %2 bytes reached %3</source>
        <translation>Vain %1 / %2 tavua päätyi kohteeseen %3</translation>
    </message>
    <message>
        <source>Saved %1 kB to %2</source>
        <translation>Tallennettu %1 kB kohteeseen %2</translation>
    </message>
    <message>
        <source>Failed to load workouts: %1</source>
        <translation>Harjoitusten lataus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to load login session: %1</source>
        <translation>Istunnon lataus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to sync workouts: %1</source>
        <translation>Harjoitusten synkronointi epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to save workout: %1</source>
        <translation>Harjoituksen tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Sample data is only available for cloud workouts.</source>
        <translation>Näytedata on saatavilla vain pilviharjoituksille.</translation>
    </message>
    <message>
        <source>Could not download sample data: %1</source>
        <translation>Näytedatan lataus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Downloaded %1 kB but could not save it.</source>
        <translation>Ladattiin %1 kt mutta tallennus epäonnistui.</translation>
    </message>
    <message>
        <source>%1 kB saved to %2</source>
        <translation>%1 kt tallennettu kohteeseen %2</translation>
    </message>
    <message>
        <source>No charts found in %1 kB of sample data. Raw response saved to %2.</source>
        <translation>Käyriä ei löytynyt %1 kt:n näytedatasta. Raakavastaus tallennettu: %2.</translation>
    </message>
    <message>
        <source>No charts found in the sample data, and it could not be saved.</source>
        <translation>Käyriä ei löytynyt näytedatasta, eikä sitä voitu tallentaa.</translation>
    </message>
    <message>
        <source>Guide listing failed: %1</source>
        <translation>Oppaiden listaus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not read the store: %1</source>
        <translation>Kaupan lukeminen epäonnistui: %1</translation>
    </message>
    <message>
        <source>%1 is not in the store listing</source>
        <translation>%1 ei ole kaupan listauksessa</translation>
    </message>
    <message>
        <source>Could not add %1: %2</source>
        <translation>Kohteen %1 lisääminen epäonnistui: %2</translation>
    </message>
    <message>
        <source>Could not remove %1: %2</source>
        <translation>Kohteen %1 poistaminen epäonnistui: %2</translation>
    </message>
    <message>
        <source>Added %1 to your library</source>
        <translation>%1 lisätty kirjastoon</translation>
    </message>
    <message>
        <source>Removed %1 from your library</source>
        <translation>%1 poistettu kirjastosta</translation>
    </message>
    <message>
        <source>Installed %1</source>
        <translation>Asennettu %1</translation>
    </message>
    <message>
        <source>Refresh the list first.</source>
        <translation>Päivitä lista ensin.</translation>
    </message>
    <message>
        <source>Removed %1 from the watch</source>
        <translation>Poistettu %1 kellosta</translation>
    </message>
    <message>
        <source>Failed to fetch records: %1</source>
        <translation>Ennätysten haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to save records: %1</source>
        <translation>Ennätysten tallennus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Failed to list watch entries: %1</source>
        <translation>Kellon merkintöjen listaus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Re-read %1 stored workouts with this watch&apos;s own field table.</source>
        <translation>Luettiin %1 tallennettua harjoitusta uudelleen tämän kellon omalla kenttätaululla.</translation>
    </message>
    <message>
        <source>%1: decode failed (%2)</source>
        <translation>%1: purku epäonnistui (%2)</translation>
    </message>
    <message>
        <source>%1: failed to save (%2)</source>
        <translation>%1: tallennus epäonnistui (%2)</translation>
    </message>
    <message>
        <source>%1 is not a plugin file.</source>
        <translation>%1 ei ole liitännäistiedosto.</translation>
    </message>
    <message>
        <source>The watch no longer has %1. Refresh the list.</source>
        <translation>Kellossa ei ole enää tiedostoa %1. Päivitä lista.</translation>
    </message>
    <message>
        <source>That entry has no id to remove.</source>
        <translation>Tällä rivillä ei ole tunnistetta jolla poistaa.</translation>
    </message>
    <message>
        <source>Uninstalling %1 failed: %2</source>
        <translation>Kohteen %1 poisto ei onnistunut: %2</translation>
    </message>
    <message>
        <source>Uninstalled %1</source>
        <translation>Poistettu %1</translation>
    </message>
    <message>
        <source>Could not remove %1. Uninstall: %2. Delete: %3</source>
        <translation>Kohteen %1 poisto ei onnistunut. Poisto listalta: %2. Tiedoston poisto: %3</translation>
    </message>
    <message>
        <source>Enter the network&apos;s name.</source>
        <translation>Syötä verkon nimi.</translation>
    </message>
    <message>
        <source>Saved %1 with no passphrase.</source>
        <translation>Tallennettiin %1 ilman salasanaa.</translation>
    </message>
    <message>
        <source>Could not store the passphrase: %1</source>
        <translation>Salasanan tallennus ei onnistunut: %1</translation>
    </message>
    <message>
        <source>Saved %1.</source>
        <translation>Tallennettiin %1.</translation>
    </message>
    <message>
        <source>Forgot the network.</source>
        <translation>Verkko unohdettu.</translation>
    </message>
    <message>
        <source>Save a network first.</source>
        <translation>Tallenna verkko ensin.</translation>
    </message>
    <message>
        <source>Could not read the watch&apos;s capabilities: %1</source>
        <translation>Kellon kyvykkyyksien luku ei onnistunut: %1</translation>
    </message>
    <message>
        <source>This watch says it has no WiFi (no hw_wifi in its capabilities).</source>
        <translation>Tämä kello ilmoittaa ettei siinä ole wifiä (kyvykkyyksissä ei ole hw_wifi).</translation>
    </message>
    <message>
        <source>WiFi enabled (%1).</source>
        <translation>Wifi kytketty päälle (%1).</translation>
    </message>
    <message>
        <source>WiFi enabled (%1; %2 was refused: %3).</source>
        <translation>Wifi kytketty päälle (%1; %2 hylättiin: %3).</translation>
    </message>
    <message>
        <source>Could not switch WiFi on. %1: %2. %3: %4.</source>
        <translation>Wifin kytkeminen päälle ei onnistunut. %1: %2. %3: %4.</translation>
    </message>
    <message>
        <source>%1 Could not read the passphrase: %2</source>
        <translation>%1 Salasanan luku ei onnistunut: %2</translation>
    </message>
    <message>
        <source>%1 The join request failed: %2</source>
        <translation>%1 Liittymispyyntö ei onnistunut: %2</translation>
    </message>
    <message>
        <source>%1 Join reply: %2. Status: %3.</source>
        <translation>%1 Liittymisvastaus: %2. Tila: %3.</translation>
    </message>
    <message>
        <source>Enabled: %1. Saved slots: %2. Status: %3.</source>
        <translation>Päällä: %1. Tallennetut paikat: %2. Tila: %3.</translation>
    </message>
    <message>
        <source>Could not read the watch&apos;s plugin registry (%1): %2</source>
        <translation>Kellon liitännäisrekisterin luku ei onnistunut (%1): %2</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud first - the watch needs a credential of its own, and only the cloud can mint one.</source>
        <translation>Kirjaudu ensin Suunnon pilveen - kello tarvitsee oman tunnisteensa, ja vain pilvi voi luoda sen.</translation>
    </message>
    <message>
        <source>The cloud would not give the watch a key: %1</source>
        <translation>Pilvi ei antanut kellolle tunnistetta: %1</translation>
    </message>
    <message>
        <source>Could not write the cloud URL: %1</source>
        <translation>Pilven osoitteen kirjoitus ei onnistunut: %1</translation>
    </message>
    <message>
        <source>Could not write the watch&apos;s key: %1</source>
        <translation>Kellon tunnisteen kirjoitus ei onnistunut: %1</translation>
    </message>
    <message>
        <source>Cloud credentials written (key of %1 characters).</source>
        <translation>Pilvitunnukset kirjoitettu (tunniste %1 merkkiä).</translation>
    </message>
    <message>
        <source>%1 The weather sync failed: %2</source>
        <translation>%1 Sään synkronointi ei onnistunut: %2</translation>
    </message>
    <message>
        <source>Map catalogue failed: %1</source>
        <translation>Karttaluettelon haku ei onnistunut: %1</translation>
    </message>
    <message>
        <source>Map library failed: %1</source>
        <translation>Karttakirjaston haku ei onnistunut: %1</translation>
    </message>
    <message>
        <source>The cloud would not take that region: %1</source>
        <translation>Pilvi ei ottanut aluetta vastaan: %1</translation>
    </message>
    <message>
        <source>Added to the library.</source>
        <translation>Lisätty kirjastoon.</translation>
    </message>
    <message>
        <source>The cloud would not drop that region: %1</source>
        <translation>Pilvi ei poistanut aluetta: %1</translation>
    </message>
    <message>
        <source>Removed from the library.</source>
        <translation>Poistettu kirjastosta.</translation>
    </message>
    <message>
        <source>%1 %2 The watch would not take the map selection: %3</source>
        <translation>%1 %2 Kello ei ottanut karttavalintaa vastaan: %3</translation>
    </message>
    <message>
        <source>%1 The watch was not told: %2</source>
        <translation>%1 Kellolle ei kerrottu: %2</translation>
    </message>
    <message>
        <source>%1 %2 Accept the download on the watch; it holds %3 area(s) so far.</source>
        <translation>%1 %2 Hyväksy lataus kellon näytöltä; kellossa on tähän mennessä %3 aluetta.</translation>
    </message>
    <message>
        <source>Could not read the watch&apos;s event log: %1</source>
        <translation>Kellon tapahtumalokin luku ei onnistunut: %1</translation>
    </message>
    <message>
        <source>unreadable (%1 bytes)</source>
        <translation>ei luettavissa (%1 tavua)</translation>
    </message>
    <message>
        <source>Last sync: %1. Info: %2. Current: %3.</source>
        <translation>Viimeinen synkronointi: %1. Info: %2. Nykyinen: %3.</translation>
    </message>
    <message>
        <source>The watch&apos;s log parsed to no events (%1 bytes, %2 chunks). Saved: %3</source>
        <translation>Kellon lokista ei jäsentynyt tapahtumia (%1 tavua, %2 lohkoa). Tallennettu: %3</translation>
    </message>
    <message>
        <source>Watch log: firmware %1, city %2, %3 events (last %4 shown; the read empties the log, full copy in %5): %6</source>
        <translation>Kellon loki: firmware %1, kaupunki %2, %3 tapahtumaa (näytetään %4 viimeistä; luku tyhjentää lokin, koko kopio: %5): %6</translation>
    </message>
    <message>
        <source>%1 Subscribed to /Weather/Sync (%2 bytes: %3). The watch fetches the forecast itself over WiFi now that it has a credential; look at its weather view in a minute.</source>
        <translation>%1 Tilattu /Weather/Sync (%2 tavua: %3). Kello hakee ennusteen itse wifillä nyt kun sillä on tunniste; katso sen sääsivua hetken päästä.</translation>
    </message>
    <message>
        <source>%1 bytes, nothing printable</source>
        <translation>%1 tavua, ei luettavaa tekstiä</translation>
    </message>
    <message>
        <source>Nothing new on the watch - all %1 of its workouts are already here.</source>
        <translation>Kellossa ei ole uutta - kaikki %1 harjoitusta on jo täällä.</translation>
    </message>
    <message>
        <source>%1 more not tried - the watch disconnected</source>
        <translation>%1 muuta jäi yrittämättä - kellon yhteys katkesi</translation>
    </message>
    <message>
        <source>No new nights on the watch.</source>
        <translation>Kellossa ei ole uusia öitä.</translation>
    </message>
    <message>
        <source>The watch gave no daily activity. Steps and calories cannot be read from this watch yet - the log has the details.</source>
        <translation>Kello ei antanut päivittäistä aktiivisuutta. Askeleita ja kaloreita ei pystytä vielä lukemaan tästä kellosta - tarkemmat tiedot ovat logissa.</translation>
    </message>
    <message>
        <source>This build carries no notification service to install.</source>
        <translation>Tämä käännös ei sisällä asennettavaa ilmoituspalvelua.</translation>
    </message>
    <message>
        <source>Could not read the bundled service: %1</source>
        <translation>Mukana tulevan palvelun lukeminen ei onnistunut: %1</translation>
    </message>
    <message>
        <source>No Downloads folder to write the service to.</source>
        <translation>Latauskansiota ei löytynyt, joten palvelua ei voitu kirjoittaa.</translation>
    </message>
    <message>
        <source>Saved the service to %1, but nothing on the phone offered to install it. Open it from the file manager.</source>
        <translation>Palvelu tallennettiin kohteeseen %1, mutta mikään puhelimessa ei tarjoutunut asentamaan sitä. Avaa se tiedostonhallinnasta.</translation>
    </message>
    <message>
        <source>Confirm the install on screen. If it is refused, allow untrusted software in Settings first.</source>
        <translation>Vahvista asennus näytöltä. Jos se torjutaan, salli ensin epäluotettavat ohjelmat asetuksista.</translation>
    </message>
    <message>
        <source>Synced %1 of the watch&apos;s %2 workouts; %3 were already here.</source>
        <translation>Synkronoitiin %1 kellon %2 harjoituksesta; %3 oli jo täällä.</translation>
    </message>
    <message>
        <source>Synced %1 of the watch&apos;s %2 workouts; %3 were already here. Failed: %4</source>
        <translation>Synkronoitiin %1 kellon %2 harjoituksesta; %3 oli jo täällä. Epäonnistui: %4</translation>
    </message>
    <message>
        <source>Read from the watch: %1 nights, %2 recovery, %3 activity.</source>
        <translation>Kellosta luettiin: %1 yötä, %2 palautumista, %3 aktiivisuutta.</translation>
    </message>
    <message>
        <source>No new recovery samples.</source>
        <translation>Ei uusia palautumisnäytteitä.</translation>
    </message>
    <message>
        <source>Recovery returned %1 bytes but no readable samples.</source>
        <translation>Palautuminen palautti %1 tavua mutta ei luettavia näytteitä.</translation>
    </message>
    <message>
        <source>The watch did not connect. Is it nearby, with Bluetooth on?</source>
        <translation>Kello ei yhdistynyt. Onko se lähellä ja Bluetooth päällä?</translation>
    </message>
    <message>
        <source>Connecting to the watch...</source>
        <translation>Yhdistetään kelloon...</translation>
    </message>
</context>
<context>
    <name>BluezAdapter</name>
    <message>
        <source>Could not reach BlueZ (org.bluez): %1</source>
        <translation>BlueZ-palveluun ei saatu yhteyttä (org.bluez): %1</translation>
    </message>
    <message>
        <source>No Bluetooth adapter found</source>
        <translation>Bluetooth-sovitinta ei löytynyt</translation>
    </message>
    <message>
        <source>Could not list Bluetooth devices: %1</source>
        <translation>Bluetooth-laitteiden listaus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not start scanning: %1</source>
        <translation>Haun käynnistys epäonnistui: %1</translation>
    </message>
</context>
<context>
    <name>CoverPage</name>
    <message>
        <source>%1 workouts</source>
        <extracomment>%1 is a number of workouts</extracomment>
        <translation>%1 harjoitusta</translation>
    </message>
    <message>
        <source>Fitness</source>
        <translation>Kunto</translation>
    </message>
    <message>
        <source>Fatigue</source>
        <translation>Rasitus</translation>
    </message>
    <message>
        <source>Form</source>
        <translation>Vire</translation>
    </message>
    <message>
        <source>Nothing synced yet</source>
        <translation>Ei vielä synkronoitua</translation>
    </message>
    <message>
        <source>steps</source>
        <translation>askelta</translation>
    </message>
</context>
<context>
    <name>EndurainAccount</name>
    <message>
        <source>The Endurain session has ended - sign in again.</source>
        <translation>Endurain-istunto on päättynyt – kirjaudu uudelleen.</translation>
    </message>
    <message>
        <source>Sign in to Endurain first.</source>
        <translation>Kirjaudu ensin Enduraiin.</translation>
    </message>
    <message>
        <source>%1 workouts already on the phone are not sent automatically. You can send them below.</source>
        <translation>%1 puhelimessa jo olevaa harjoitusta ei lähetetä automaattisesti. Voit lähettää ne alta.</translation>
    </message>
    <message>
        <source>Enter the server address, the user name and the password.</source>
        <translation>Anna palvelimen osoite, käyttäjätunnus ja salasana.</translation>
    </message>
    <message>
        <source>Signing in…</source>
        <translation>Kirjaudutaan…</translation>
    </message>
    <message>
        <source>Enter the code from your authenticator app.</source>
        <translation>Anna todennussovelluksen koodi.</translation>
    </message>
    <message>
        <source>The server did not accept the sign-in: %1</source>
        <translation>Palvelin ei hyväksynyt kirjautumista: %1</translation>
    </message>
    <message>
        <source>Could not sign in: %1</source>
        <translation>Kirjautuminen ei onnistunut: %1</translation>
    </message>
    <message>
        <source>Signed in to %1 as %2.</source>
        <translation>Kirjauduttu palvelimelle %1 käyttäjänä %2.</translation>
    </message>
    <message>
        <source>Signed out of Endurain.</source>
        <translation>Kirjauduttu ulos Endurainista.</translation>
    </message>
    <message>
        <source>Could not store the Endurain session: %1</source>
        <translation>Endurain-istuntoa ei voitu tallentaa: %1</translation>
    </message>
    <message>
        <source>Could not read the stored Endurain session: %1</source>
        <translation>Tallennettua Endurain-istuntoa ei voitu lukea: %1</translation>
    </message>
    <message>
        <source>it is empty</source>
        <translation>se on tyhjä</translation>
    </message>
    <message>
        <source>Sending %1 older workouts.</source>
        <translation>Lähetetään %1 vanhempaa harjoitusta.</translation>
    </message>
    <message>
        <source>Nothing to send - every workout is already on the server.</source>
        <translation>Ei mitään lähetettävää – kaikki harjoitukset ovat jo palvelimella.</translation>
    </message>
    <message>
        <source>there is no session - sign in again</source>
        <translation>istuntoa ei ole – kirjaudu uudelleen</translation>
    </message>
    <message>
        <source>the server&apos;s answer named no import job</source>
        <translation>palvelimen vastauksessa ei ollut tuontitehtävää</translation>
    </message>
    <message>
        <source>the session has ended - sign in again</source>
        <translation>istunto on päättynyt – kirjaudu uudelleen</translation>
    </message>
    <message>
        <source>the server lost track of an import</source>
        <translation>palvelin hukkasi tuonnin</translation>
    </message>
    <message>
        <source>the import failed</source>
        <translation>tuonti epäonnistui</translation>
    </message>
    <message>
        <source>an import is still running on the server</source>
        <translation>tuonti on yhä kesken palvelimella</translation>
    </message>
    <message>
        <source>Sent %1 workouts to Endurain, then stopped: %2</source>
        <translation>Lähetettiin %1 harjoitusta Enduraiin, sitten pysähdyttiin: %2</translation>
    </message>
    <message>
        <source>Sent %1 workouts to Endurain. %2 could not be sent.</source>
        <translation>Lähetettiin %1 harjoitusta Enduraiin. %2 ei voitu lähettää.</translation>
    </message>
    <message>
        <source>Sent %1 workouts to Endurain.</source>
        <translation>Lähetettiin %1 harjoitusta Enduraiin.</translation>
    </message>
    <message>
        <source>Wrote %1 health records to Endurain, then stopped: %2</source>
        <translation>Kirjoitettiin %1 terveystietuetta Endurainiin ja pysähdyttiin: %2</translation>
    </message>
    <message>
        <source>Wrote %1 health records to Endurain. %2 could not be written: %3</source>
        <translation>Kirjoitettiin %1 terveystietuetta Endurainiin. %2 ei voitu kirjoittaa: %3</translation>
    </message>
    <message>
        <source>Endurain already has the health records.</source>
        <translation>Endurainissa on jo kaikki terveystiedot.</translation>
    </message>
    <message>
        <source>Wrote %1 health records to Endurain.</source>
        <translation>Kirjoitettiin %1 terveystietuetta Endurainiin.</translation>
    </message>
</context>
<context>
    <name>EndurainClient</name>
    <message>
        <source>Server returned HTTP %1</source>
        <translation>Palvelin vastasi HTTP %1</translation>
    </message>
    <message>
        <source>Not signed in</source>
        <translation>Ei kirjautunut</translation>
    </message>
    <message>
        <source>The session has ended - sign in again</source>
        <translation>Istunto on päättynyt – kirjaudu uudelleen</translation>
    </message>
    <message>
        <source>Could not renew the session</source>
        <translation>Istuntoa ei voitu uusia</translation>
    </message>
    <message>
        <source>No server address set</source>
        <translation>Palvelimen osoitetta ei ole asetettu</translation>
    </message>
    <message>
        <source>The sign-in was not started</source>
        <translation>Kirjautumista ei aloitettu</translation>
    </message>
    <message>
        <source>The server&apos;s answer was not understood</source>
        <translation>Palvelimen vastausta ei ymmärretty</translation>
    </message>
    <message>
        <source>There is no file to send</source>
        <translation>Lähetettävää tiedostoa ei ole</translation>
    </message>
</context>
<context>
    <name>EndurainHealthSender</name>
    <message>
        <source>the session has ended - sign in again</source>
        <translation>istunto on päättynyt – kirjaudu uudelleen</translation>
    </message>
    <message>
        <source>could not read Endurain&apos;s health records: %1</source>
        <translation>Endurainin terveystietueita ei voitu lukea: %1</translation>
    </message>
    <message>
        <source>Endurain keeps asking for a pause</source>
        <translation>Endurain pyytää yhä taukoa</translation>
    </message>
    <message>
        <source>Endurain is not answering (%1)</source>
        <translation>Endurain ei vastaa (%1)</translation>
    </message>
    <message>
        <source>last %1 days</source>
        <translation>viimeiset %1 päivää</translation>
    </message>
    <message>
        <source>all</source>
        <translation>kaikki</translation>
    </message>
</context>
<context>
    <name>HealthPage</name>
    <message>
        <source>%1 h %2 min</source>
        <translation>%1 h %2 min</translation>
    </message>
    <message>
        <source>%1 min</source>
        <translation>%1 min</translation>
    </message>
    <message>
        <source>Sync health from watch</source>
        <translation>Synkronoi terveysdata kellosta</translation>
    </message>
    <message>
        <source>Sync health data</source>
        <translation>Synkronoi terveysdata</translation>
    </message>
    <message>
        <source>Upload %1 entries to Suunto</source>
        <translation>Lähetä %1 merkintää Suuntoon</translation>
    </message>
    <message>
        <source>Health</source>
        <translation>Terveys</translation>
    </message>
    <message>
        <source>Nothing synced yet. Pull down to fetch what the watch has uploaded to the cloud.</source>
        <translation>Ei vielä synkronoitua dataa. Vedä alas hakeaksesi mitä kello on lähettänyt pilveen.</translation>
    </message>
    <message>
        <source>Last night</source>
        <translation>Viime yö</translation>
    </message>
    <message>
        <source>Slept</source>
        <translation>Unta</translation>
    </message>
    <message>
        <source>Deep</source>
        <translation>Syvä</translation>
    </message>
    <message>
        <source>REM</source>
        <translation>REM</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>Kevyt</translation>
    </message>
    <message>
        <source>Quality</source>
        <translation>Laatu</translation>
    </message>
    <message>
        <source>Avg heart rate</source>
        <translation>Keskisyke</translation>
    </message>
    <message>
        <source>Lowest heart rate</source>
        <translation>Alin syke</translation>
    </message>
    <message>
        <source>HRV</source>
        <translation>HRV</translation>
    </message>
    <message>
        <source>SpO2</source>
        <translation>SpO2</translation>
    </message>
    <message>
        <source>Bedtime</source>
        <translation>Nukkumaanmeno</translation>
    </message>
    <message>
        <source>Recovery</source>
        <translation>Palautuminen</translation>
    </message>
    <message>
        <source>Resource balance</source>
        <translation>Voimavarat</translation>
    </message>
    <message>
        <source>State</source>
        <translation>Tila</translation>
    </message>
    <message>
        <source>Measured</source>
        <translation>Mitattu</translation>
    </message>
    <message>
        <source>Activity</source>
        <translation>Aktiivisuus</translation>
    </message>
    <message>
        <source>Steps today</source>
        <translation>Askeleet tänään</translation>
    </message>
    <message>
        <source>Energy today</source>
        <translation>Energia tänään</translation>
    </message>
    <message>
        <source>%1 kcal</source>
        <translation>%1 kcal</translation>
    </message>
    <message>
        <source>Latest heart rate</source>
        <translation>Viimeisin syke</translation>
    </message>
    <message>
        <source>Calories</source>
        <translation>Kalorit</translation>
    </message>
    <message>
        <source>Steps</source>
        <translation>Askeleet</translation>
    </message>
    <message>
        <source>Sleep</source>
        <translation>Uni</translation>
    </message>
    <message>
        <source>Sleep quality</source>
        <translation>Unen laatu</translation>
    </message>
    <message>
        <source>Last 30 days</source>
        <translation>Viimeiset 30 päivää</translation>
    </message>
    <message>
        <source>Line</source>
        <translation>Viiva</translation>
    </message>
    <message>
        <source>and</source>
        <translation>ja</translation>
    </message>
    <message>
        <source>%1 - %2</source>
        <translation>%1 - %2</translation>
    </message>
    <message>
        <source>Earlier days</source>
        <translation>Aiemmat päivät</translation>
    </message>
    <message>
        <source>%1 steps  ·  %2 kcal</source>
        <translation>%1 askelta  ·  %2 kcal</translation>
    </message>
    <message>
        <source>slept %1</source>
        <translation>unta %1</translation>
    </message>
</context>
<context>
    <name>LoginPage</name>
    <message>
        <source>Sign in to Suunto</source>
        <translation>Kirjaudu Suuntoon</translation>
    </message>
    <message>
        <source>Email</source>
        <translation>Sähköposti</translation>
    </message>
    <message>
        <source>Password</source>
        <translation>Salasana</translation>
    </message>
    <message>
        <source>Signing in…</source>
        <translation>Kirjaudutaan…</translation>
    </message>
    <message>
        <source>Sign in</source>
        <translation>Kirjaudu</translation>
    </message>
</context>
<context>
    <name>MainPage</name>
    <message>
        <source>%1 h %2 min</source>
        <translation>%1 h %2 min</translation>
    </message>
    <message>
        <source>%1 min</source>
        <translation>%1 min</translation>
    </message>
    <message>
        <source>%1h %2min</source>
        <translation>%1 h %2 min</translation>
    </message>
    <message>
        <source>%1min</source>
        <translation>%1 min</translation>
    </message>
    <message>
        <source>Choose a FIT file</source>
        <translation>Valitse FIT-tiedosto</translation>
    </message>
    <message>
        <source>Settings</source>
        <translation>Asetukset</translation>
    </message>
    <message>
        <source>Records</source>
        <translation>Ennätykset</translation>
    </message>
    <message>
        <source>SuuntoPlus</source>
        <translation>SuuntoPlus</translation>
    </message>
    <message>
        <source>Import a FIT file</source>
        <translation>Tuo FIT-tiedosto</translation>
    </message>
    <message>
        <source>Send %1 workouts from phone to cloud</source>
        <translation>Lähetä %1 harjoitusta puhelimesta pilveen</translation>
    </message>
    <message>
        <source>%1 · Connected</source>
        <translation>%1 · Yhdistetty</translation>
    </message>
    <message>
        <source>%1 · Not connected</source>
        <translation>%1 · Ei yhteyttä</translation>
    </message>
    <message>
        <source>The watch may have forgotten this phone. Remove it in Settings &gt; Bluetooth and pair it again.</source>
        <translation>Kello on ehkä unohtanut tämän puhelimen. Poista se kohdasta Asetukset &gt; Bluetooth ja pariuta uudelleen.</translation>
    </message>
    <message>
        <source>Signed in as %1</source>
        <translation>Kirjautuneena: %1</translation>
    </message>
    <message>
        <source>this month</source>
        <translation>tässä kuussa</translation>
    </message>
    <message>
        <source>session</source>
        <translation>harjoitus</translation>
    </message>
    <message>
        <source>sessions</source>
        <translation>harjoitusta</translation>
    </message>
    <message>
        <source>Fitness</source>
        <translation>Kunto</translation>
    </message>
    <message>
        <source>Fatigue</source>
        <translation>Rasitus</translation>
    </message>
    <message>
        <source>Form</source>
        <translation>Vire</translation>
    </message>
    <message>
        <source>watch</source>
        <translation>kello</translation>
    </message>
    <message>
        <source>imported</source>
        <translation>tuotu</translation>
    </message>
    <message>
        <source>%1 km · %2</source>
        <translation>%1 km · %2</translation>
    </message>
    <message>
        <source>No workouts yet</source>
        <translation>Ei vielä harjoituksia</translation>
    </message>
    <message>
        <source>Pull down and sync to fetch your workout history</source>
        <translation>Vedä alas ja synkronoi hakeaksesi harjoitushistorian</translation>
    </message>
    <message>
        <source>Pair a Suunto watch or sign in to your Suunto account to get started</source>
        <translation>Parita Suunto-kello tai kirjaudu Suunto-tilille aloittaaksesi</translation>
    </message>
    <message numerus="yes">
        <source>%n workout(s) newer than these figures have no training stress score yet - sync the cloud.</source>
        <translation>
            <numerusform>%n harjoitus on näitä lukuja uudempi eikä sille ole vielä kuormalukemaa - synkronoi pilvi.</numerusform>
            <numerusform>%n harjoitusta on näitä lukuja uudempia eikä niille ole vielä kuormalukemaa - synkronoi pilvi.</numerusform>
        </translation>
    </message>
    <message>
        <source>Syncing workouts from the cloud…</source>
        <translation>Synkronoidaan harjoituksia pilvestä…</translation>
    </message>
    <message>
        <source>Syncing workouts from the watch…</source>
        <translation>Synkronoidaan harjoituksia kellosta…</translation>
    </message>
    <message>
        <source>Syncing health data…</source>
        <translation>Synkronoidaan terveysdataa…</translation>
    </message>
    <message>
        <source>Uploading to the cloud…</source>
        <translation>Lähetetään pilveen…</translation>
    </message>
    <message>
        <source>Sync everything</source>
        <translation>Synkronoi kaikki</translation>
    </message>
    <message>
        <source>Sync from the watch</source>
        <translation>Synkronoi kellosta</translation>
    </message>
    <message>
        <source>Sync with the cloud</source>
        <translation>Synkronoi pilven kanssa</translation>
    </message>
    <message>
        <source>Sending to Endurain…</source>
        <translation>Lähetetään Enduraiin…</translation>
    </message>
</context>
<context>
    <name>MapCanvas</name>
    <message>
        <source>That address serves image tiles, which this version cannot draw yet. A vector source such as the default works.</source>
        <translation>Tuo osoite tarjoaa kuvalaattoja, joita tämä versio ei vielä osaa piirtää. Vektorilähde, kuten oletus, toimii.</translation>
    </message>
</context>
<context>
    <name>MapTileSource</name>
    <message>
        <source>No map tile address set</source>
        <translation>Karttalaattojen osoitetta ei ole asetettu</translation>
    </message>
    <message>
        <source>That address did not answer with TileJSON. Give a {z}/{x}/{y} template instead.</source>
        <translation>Tuo osoite ei vastannut TileJSONilla. Anna sen sijaan {z}/{x}/{y}-malli.</translation>
    </message>
    <message>
        <source>The map source listed no tiles</source>
        <translation>Karttalähde ei luetellut yhtään laattaa</translation>
    </message>
</context>
<context>
    <name>MdsWhiteboardClient</name>
    <message>
        <source>Disconnected</source>
        <translation>Yhteys katkaistu</translation>
    </message>
    <message>
        <source>Could not list GATT objects: %1</source>
        <translation>GATT-objektien listaus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Whiteboard service found but write/notify characteristics are missing</source>
        <translation>Yhteyspalvelu löytyi mutta kirjoitus-/ilmoituskanavat puuttuvat</translation>
    </message>
    <message>
        <source>Could not subscribe to watch notifications: %1</source>
        <translation>Kellon ilmoituksiin ei voitu tilata: %1</translation>
    </message>
    <message>
        <source>Could not send session handshake: %1</source>
        <translation>Istuntokättelyä ei voitu lähettää: %1</translation>
    </message>
    <message>
        <source>Watch didn&apos;t acknowledge the session handshake (TYPE=0x13) - GET requests would time out too</source>
        <translation>Kello ei kuitannut istuntokättelyä (TYPE=0x13) – myös GET-pyynnöt aikakatkaistaisiin</translation>
    </message>
    <message>
        <source>Whiteboard channel isn&apos;t ready yet</source>
        <translation>Yhteyskanava ei ole vielä valmis</translation>
    </message>
    <message>
        <source>Write failed: %1</source>
        <translation>Kirjoitus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Timed out waiting for the watch to respond</source>
        <translation>Kellon vastausta odotettiin liian kauan</translation>
    </message>
    <message>
        <source>Another bulk fetch is already in progress</source>
        <translation>Toinen joukkohaku on jo käynnissä</translation>
    </message>
    <message>
        <source>GET %1 failed: %2</source>
        <translation>GET %1 epäonnistui: %2</translation>
    </message>
    <message>
        <source>Stream-start trigger failed: %1</source>
        <translation>Virran aloitus epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not build the stream-start trigger: %1</source>
        <translation>Virran aloituspyyntöä ei voitu rakentaa: %1</translation>
    </message>
    <message>
        <source>Entries fetch failed: %1</source>
        <translation>Merkintöjen haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>Entries response didn&apos;t decode to any entries (%1 byte body)</source>
        <translation>Merkintävastauksesta ei purkautunut yhtään merkintää (%1 tavun runko)</translation>
    </message>
    <message>
        <source>GET %1 was acked with an unusably short body</source>
        <translation>GET %1 sai liian lyhyen vastauksen</translation>
    </message>
    <message>
        <source>Paged read at offset %1 failed: %2</source>
        <translation>Sivutettu luku kohdasta %1 epäonnistui: %2</translation>
    </message>
    <message>
        <source>Paged read at offset %1 returned only %2 bytes</source>
        <translation>Sivutettu luku kohdasta %1 palautti vain %2 tavua</translation>
    </message>
    <message>
        <source>Could not build the delete setup: %1</source>
        <translation>Poiston alustusta ei voitu rakentaa: %1</translation>
    </message>
    <message>
        <source>Deleting %1 failed: %2</source>
        <translation>Kohteen %1 poisto epäonnistui: %2</translation>
    </message>
    <message>
        <source>Listing %1 failed: %2</source>
        <translation>Hakemiston %1 listaus epäonnistui: %2</translation>
    </message>
    <message>
        <source>Listing %1 answered %2</source>
        <translation>Hakemiston %1 listaus vastasi %2</translation>
    </message>
    <message>
        <source>GET %1 acked with an unusably short body</source>
        <translation>GET %1 sai liian lyhyen vastauksen</translation>
    </message>
    <message>
        <source>not on this watch</source>
        <translation>ei tässä kellossa</translation>
    </message>
    <message>
        <source>Reading %1 failed: %2</source>
        <translation>Kohteen %1 lukeminen epäonnistui: %2</translation>
    </message>
    <message>
        <source>Fetch on %1 failed: %2</source>
        <translation>Haku kohteesta %1 epäonnistui: %2</translation>
    </message>
    <message>
        <source>No ephemeris data to send</source>
        <translation>Ei lähetettävää efemeridi-dataa</translation>
    </message>
    <message>
        <source>This watch does not accept an ephemeris upload</source>
        <translation>Tämä kello ei ota vastaan efemeridilatausta</translation>
    </message>
    <message>
        <source>The watch refused to start the upload: %1</source>
        <translation>Kello ei suostunut aloittamaan lähetystä: %1</translation>
    </message>
    <message>
        <source>Install location fetch failed: %1</source>
        <translation>Asennuspaikan haku epäonnistui: %1</translation>
    </message>
    <message>
        <source>No install location in the watch&apos;s %1-byte reply</source>
        <translation>Kellon %1 tavun vastauksessa ei ole asennuspaikkaa</translation>
    </message>
    <message>
        <source>Nothing to install</source>
        <translation>Ei mitään asennettavaa</translation>
    </message>
    <message>
        <source>Could not ask the watch where plugins go: %1</source>
        <translation>Kellolta ei saatu liitännäisten sijaintia: %1</translation>
    </message>
    <message>
        <source>Could not create the zapp directory: %1</source>
        <translation>Zapp-hakemiston luonti epäonnistui: %1</translation>
    </message>
    <message>
        <source>GET /Meta/Hash failed: %1</source>
        <translation>GET /Meta/Hash epäonnistui: %1</translation>
    </message>
    <message>
        <source>Could not build the stream setup: %1</source>
        <translation>Virran alustusta ei voitu rakentaa: %1</translation>
    </message>
    <message>
        <source>Could not name %1 on the watch: %2</source>
        <translation>Kohteen %1 nimeäminen kellossa epäonnistui: %2</translation>
    </message>
    <message>
        <source>Stream setup step %1 of %2 failed: %3</source>
        <translation>Virran alustusaskel %1/%2 epäonnistui: %3</translation>
    </message>
    <message>
        <source>Stream setup step %1 of %2 answered %3</source>
        <translation>Virran alustusaskel %1/%2 vastasi %3</translation>
    </message>
    <message>
        <source>Install stopped after %1 of %2 bytes: %3</source>
        <translation>Asennus pysähtyi %1/%2 tavun jälkeen: %3</translation>
    </message>
    <message>
        <source>The watch rejected the install at %1 of %2 bytes (status %3)</source>
        <translation>Kello hylkäsi asennuksen kohdassa %1/%2 tavua (status %3)</translation>
    </message>
    <message>
        <source>Upload stopped after %1 of %2 bytes: %3</source>
        <translation>Lähetys keskeytyi %1/%2 tavun kohdalla: %3</translation>
    </message>
    <message>
        <source>The watch rejected the upload at %1 of %2 bytes (status %3)</source>
        <translation>Kello hylkäsi lähetyksen %1/%2 tavun kohdalla (tila %3)</translation>
    </message>
    <message>
        <source>Data sent, but GET %1 failed: %2</source>
        <translation>Data lähetetty, mutta GET %1 epäonnistui: %2</translation>
    </message>
    <message>
        <source>Data sent, but %1 acked oddly</source>
        <translation>Data lähetetty, mutta %1 kuittasi oudosti</translation>
    </message>
    <message>
        <source>Data sent, but the watch would not load it: %1</source>
        <translation>Data lähetetty, mutta kello ei suostunut lataamaan sitä: %1</translation>
    </message>
    <message>
        <source>Data sent, but the watch refused to load it (status %1)</source>
        <translation>Data lähetetty, mutta kello kieltäytyi lataamasta sitä (tila %1)</translation>
    </message>
    <message>
        <source>PUT %1 failed: %2</source>
        <translation>PUT %1 epäonnistui: %2</translation>
    </message>
    <message>
        <source>Timeline render request failed: %1</source>
        <translation>Aikajanan luontipyyntö epäonnistui: %1</translation>
    </message>
    <message>
        <source>GET /Dev/FileSystem/Stream failed: %1</source>
        <translation>GET /Dev/FileSystem/Stream epäonnistui: %1</translation>
    </message>
    <message>
        <source>Filesystem stream acked with a short body</source>
        <translation>Tiedostovirta vastasi liian lyhyesti</translation>
    </message>
    <message>
        <source>The watch acked %1 with an unusably short body</source>
        <translation>Kello kuittasi kohteen %1 liian lyhyellä rungolla</translation>
    </message>
    <message>
        <source>The notification is %1 bytes, and the watch takes at most %2</source>
        <translation>Ilmoitus on %1 tavua, ja kello ottaa vastaan enintään %2</translation>
    </message>
    <message>
        <source>The watch did not answer the notification: %1</source>
        <translation>Kello ei vastannut ilmoitukseen: %1</translation>
    </message>
    <message>
        <source>The watch refused the notification (status %1)</source>
        <translation>Kello hylkäsi ilmoituksen (tila %1)</translation>
    </message>
    <message>
        <source>The watch did not answer the removal: %1</source>
        <translation>Kello ei vastannut poistoon: %1</translation>
    </message>
    <message>
        <source>The watch has no notification with that id</source>
        <translation>Kellossa ei ole ilmoitusta tuolla tunnisteella</translation>
    </message>
    <message>
        <source>The watch refused the removal (status %1)</source>
        <translation>Kello hylkäsi poiston (tila %1)</translation>
    </message>
    <message>
        <source>The %1 trigger failed: %2</source>
        <translation>Resurssin %1 laukaisu ei onnistunut: %2</translation>
    </message>
    <message>
        <source>The render request failed: %1</source>
        <translation>Renderöintipyyntö ei onnistunut: %1</translation>
    </message>
    <message>
        <source>No bulk data arrived before the silence timeout (%1, trigger answered %2, %3 chunks seen)</source>
        <translation>Joukkodataa ei saapunut ennen aikakatkaisua (%1, laukaisin vastasi %2, %3 lohkoa nähty)</translation>
    </message>
    <message>
        <source>Paged read at offset %1 was refused with status %2</source>
        <translation>Sivutettu luku kohdasta %1 hylättiin, tila %2</translation>
    </message>
</context>
<context>
    <name>OfflineMapsPage</name>
    <message>
        <source>Refresh</source>
        <translation>Päivitä</translation>
    </message>
    <message>
        <source>Show every region</source>
        <translation>Näytä kaikki alueet</translation>
    </message>
    <message>
        <source>Show only mine</source>
        <translation>Näytä vain omat</translation>
    </message>
    <message>
        <source>Offline maps</source>
        <translation>Offline-kartat</translation>
    </message>
    <message>
        <source>Connect the watch and pull down to refresh.</source>
        <translation>Yhdistä kello ja päivitä vetämällä alas.</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud to see the regions.</source>
        <translation>Kirjaudu Suunnon pilveen nähdäksesi alueet.</translation>
    </message>
    <message>
        <source>In your library</source>
        <translation>Kirjastossa</translation>
    </message>
    <message>
        <source>Add and tell the watch</source>
        <translation>Lisää ja kerro kellolle</translation>
    </message>
    <message>
        <source>Remove from the library</source>
        <translation>Poista kirjastosta</translation>
    </message>
    <message>
        <source>Asking the cloud</source>
        <translation>Kysytään pilveltä</translation>
    </message>
    <message>
        <source>On the watch</source>
        <translation>Kellossa</translation>
    </message>
    <message>
        <source>Waiting for the watch</source>
        <translation>Odottaa kelloa</translation>
    </message>
    <message>
        <source>Downloading</source>
        <translation>Lataa</translation>
    </message>
    <message>
        <source>The watch downloads the maps itself over WiFi. Adding a region puts it in your map library and tells the watch to go and look; nothing is downloaded by the phone. The watch then asks you to accept the download on its own screen, and shows the progress there.</source>
        <translation>Kello lataa kartat itse wifin yli. Alueen lisääminen vie sen karttakirjastoosi ja kertoo kellolle, että kirjasto muuttui; puhelin ei lataa mitään. Kello pyytää sen jälkeen hyväksymään latauksen omalta näytöltään ja näyttää edistymisen siellä.</translation>
    </message>
    <message>
        <source>Search regions</source>
        <translation>Hae alueita</translation>
    </message>
    <message numerus="yes">
        <source>%n region(s)</source>
        <translation>
            <numerusform>%n alue</numerusform>
            <numerusform>%n aluetta</numerusform>
        </translation>
    </message>
    <message>
        <source>Nothing matches that.</source>
        <translation>Mikään ei vastaa hakua.</translation>
    </message>
</context>
<context>
    <name>RecordsPage</name>
    <message>
        <source>Longest distance</source>
        <translation>Pisin matka</translation>
    </message>
    <message>
        <source>Longest duration</source>
        <translation>Pisin kesto</translation>
    </message>
    <message>
        <source>Most ascent</source>
        <translation>Suurin nousu</translation>
    </message>
    <message>
        <source>Fastest pace</source>
        <translation>Nopein vauhti</translation>
    </message>
    <message>
        <source>Top speed</source>
        <translation>Huippunopeus</translation>
    </message>
    <message>
        <source>Best average speed</source>
        <translation>Paras keskinopeus</translation>
    </message>
    <message>
        <source>Best average power</source>
        <translation>Paras keskiteho</translation>
    </message>
    <message>
        <source>Half marathon</source>
        <translation>Puolimaraton</translation>
    </message>
    <message>
        <source>Marathon</source>
        <translation>Maraton</translation>
    </message>
    <message>
        <source>%1 km</source>
        <translation>%1 km</translation>
    </message>
    <message>
        <source>%1 m</source>
        <translation>%1 m</translation>
    </message>
    <message>
        <source>%1 km/h</source>
        <translation>%1 km/h</translation>
    </message>
    <message>
        <source>%1:%2 /km</source>
        <translation>%1.%2 /km</translation>
    </message>
    <message>
        <source>Fetching…</source>
        <translation>Haetaan…</translation>
    </message>
    <message>
        <source>Fetch records</source>
        <translation>Hae ennätykset</translation>
    </message>
    <message>
        <source>Records</source>
        <translation>Ennätykset</translation>
    </message>
    <message>
        <source>Fetched %1</source>
        <extracomment>%1 is a date, e.g. 5.10.2026</extracomment>
        <translation>Haettu %1</translation>
    </message>
    <message>
        <source>No records yet. Pull down to fetch them.</source>
        <translation>Ei vielä ennätyksiä. Vedä alas hakeaksesi.</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud to see records.</source>
        <translation>Kirjaudu Suunto-pilveen nähdäksesi ennätykset.</translation>
    </message>
    <message>
        <source>All time</source>
        <translation>Kaikkien aikojen</translation>
    </message>
    <message>
        <source>This year</source>
        <translation>Tänä vuonna</translation>
    </message>
</context>
<context>
    <name>SettingsPage</name>
    <message>
        <source>Settings</source>
        <translation>Asetukset</translation>
    </message>
    <message>
        <source>No watch paired</source>
        <translation>Ei paritettua kelloa</translation>
    </message>
    <message>
        <source>connected</source>
        <translation>yhdistetty</translation>
    </message>
    <message>
        <source>not connected</source>
        <translation>ei yhteyttä</translation>
    </message>
    <message>
        <source>Map</source>
        <translation>Kartta</translation>
    </message>
    <message>
        <source>Show a base map under the track</source>
        <translation>Näytä pohjakartta jäljen alla</translation>
    </message>
    <message>
        <source>Off by default: the tiles come from somebody else&apos;s servers, and a map is a want rather than a need.</source>
        <translation>Oletuksena pois: laatat tulevat jonkun toisen palvelimilta, ja kartta on halu eikä tarve.</translation>
    </message>
    <message>
        <source>Tile address</source>
        <translation>Laattojen osoite</translation>
    </message>
    <message>
        <source>Either a TileJSON address or a {z}/{x}/{y} template. The default is OpenFreeMap, which needs no account and allows this use; its attribution is drawn on the map. Vector tiles only for now - an address serving images will say so.</source>
        <translation>Joko TileJSON-osoite tai {z}/{x}/{y}-malli. Oletus on OpenFreeMap, joka ei vaadi tiliä ja sallii tämän käytön; sen lähdemerkintä piirretään kartalle. Toistaiseksi vain vektorilaatat — kuvia tarjoava osoite kertoo siitä.</translation>
    </message>
    <message>
        <source>Back to the default source</source>
        <translation>Takaisin oletuslähteeseen</translation>
    </message>
    <message>
        <source>Cover</source>
        <translation>Kansi</translation>
    </message>
    <message>
        <source>Show</source>
        <translation>Näytä</translation>
    </message>
    <message>
        <source>Latest workout</source>
        <translation>Viimeisin harjoitus</translation>
    </message>
    <message>
        <source>Lifetime totals</source>
        <translation>Kokonaismäärät</translation>
    </message>
    <message>
        <source>Fitness, fatigue and form</source>
        <translation>Kunto, rasitus ja vire</translation>
    </message>
    <message>
        <source>Last night&apos;s sleep</source>
        <translation>Viime yön uni</translation>
    </message>
    <message>
        <source>Nothing</source>
        <translation>Ei mitään</translation>
    </message>
    <message>
        <source>About</source>
        <translation>Tietoja</translation>
    </message>
    <message>
        <source>Syncs workouts and health data with a Suunto watch over Bluetooth, and with the Suunto cloud. Not affiliated with or endorsed by Suunto.</source>
        <translation>Synkronoi harjoitukset ja terveysdatan Suunto-kellon kanssa Bluetoothilla sekä Suunto-pilven kanssa. Ei liity Suuntoon eikä ole sen hyväksymä.</translation>
    </message>
    <message>
        <source>Show today&apos;s steps too</source>
        <translation>Näytä myös tämän päivän askeleet</translation>
    </message>
    <message>
        <source>Under whatever the cover shows - the day&apos;s steps and last night&apos;s sleep are not alternatives.</source>
        <translation>Sen alle mitä kansi muuten näyttää - päivän askeleet ja viime yön uni eivät ole toisensa poissulkevia.</translation>
    </message>
    <message>
        <source>Cover button</source>
        <translation>Kannen nappi</translation>
    </message>
    <message>
        <source>What the cover&apos;s one button does.</source>
        <translation>Mitä kannen nappi tekee.</translation>
    </message>
    <message>
        <source>Sync workouts from the watch</source>
        <translation>Synkronoi harjoitukset kellosta</translation>
    </message>
    <message>
        <source>Sync health data from the watch</source>
        <translation>Synkronoi terveysdata kellosta</translation>
    </message>
    <message>
        <source>Upload workouts to the cloud</source>
        <translation>Lähetä harjoitukset pilveen</translation>
    </message>
    <message>
        <source>Upload health data to the cloud</source>
        <translation>Lähetä terveysdata pilveen</translation>
    </message>
    <message>
        <source>Everything, both directions</source>
        <translation>Kaikki, molempiin suuntiin</translation>
    </message>
    <message>
        <source>Suunto: %1</source>
        <translation>Suunto: %1</translation>
    </message>
    <message>
        <source>Suunto: not signed in</source>
        <translation>Suunto: ei kirjautunut</translation>
    </message>
    <message>
        <source>Endurain: %1</source>
        <translation>Endurain: %1</translation>
    </message>
    <message>
        <source>Endurain: not signed in</source>
        <translation>Endurain: ei kirjautunut</translation>
    </message>
    <message>
        <source>Accounts</source>
        <translation>Tilit</translation>
    </message>
    <message>
        <source>Watch settings</source>
        <translation>Kellon asetukset</translation>
    </message>
</context>
<context>
    <name>StoreCategoryPage</name>
    <message numerus="yes">
        <source>%n item(s)</source>
        <translation>
            <numerusform>%n kohde</numerusform>
            <numerusform>%n kohdetta</numerusform>
        </translation>
    </message>
    <message>
        <source>In your library</source>
        <translation>Kirjastossa</translation>
    </message>
    <message>
        <source>Add to library</source>
        <translation>Lisää kirjastoon</translation>
    </message>
    <message>
        <source>Remove from library</source>
        <translation>Poista kirjastosta</translation>
    </message>
</context>
<context>
    <name>StoreItemPage</name>
    <message>
        <source>version %1</source>
        <translation>versio %1</translation>
    </message>
    <message numerus="yes">
        <source>%1 from %n review(s)</source>
        <translation>
            <numerusform>%1 yhdestä arviosta</numerusform>
            <numerusform>%1 / %n arviota</numerusform>
        </translation>
    </message>
    <message>
        <source>In your library</source>
        <translation>Kirjastossa</translation>
    </message>
    <message>
        <source>Remove from library</source>
        <translation>Poista kirjastosta</translation>
    </message>
    <message>
        <source>Add to library</source>
        <translation>Lisää kirjastoon</translation>
    </message>
</context>
<context>
    <name>StorePage</name>
    <message>
        <source>Refresh</source>
        <translation>Päivitä</translation>
    </message>
    <message>
        <source>Store</source>
        <translation>Kauppa</translation>
    </message>
    <message>
        <source>Connect the watch and pull down to refresh. The store answers a different catalogue for each watch model.</source>
        <translation>Yhdistä kello ja päivitä vetämällä alas. Kauppa vastaa eri valikoiman jokaiselle kellomallille.</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud to browse the store.</source>
        <translation>Kirjaudu Suunto-pilveen selataksesi kauppaa.</translation>
    </message>
    <message>
        <source>Reading the store</source>
        <translation>Luetaan kauppaa</translation>
    </message>
</context>
<context>
    <name>SuuntoCloudClient</name>
    <message>
        <source>This watch asks for GPS assist format %1, which isn&apos;t implemented</source>
        <translation>Tämä kello pyytää GPS-avustusmuotoa %1, jota ei ole toteutettu</translation>
    </message>
    <message>
        <source>The assist-data server returned nothing</source>
        <translation>Avustusdatapalvelin ei palauttanut mitään</translation>
    </message>
    <message>
        <source>Unexpected response from server</source>
        <translation>Odottamaton vastaus palvelimelta</translation>
    </message>
    <message>
        <source>Login failed: no session key in response</source>
        <translation>Kirjautuminen epäonnistui: vastauksessa ei istuntoavainta</translation>
    </message>
    <message>
        <source>Server error %1: %2</source>
        <translation>Palvelinvirhe %1: %2</translation>
    </message>
    <message>
        <source>Could not read any %1 entries (%2 unparseable)</source>
        <translation>Yhtään %1-merkintää ei voitu lukea (%2 jäsentymätöntä)</translation>
    </message>
    <message>
        <source>Expected a zip, got %1 bytes starting %2</source>
        <translation>Odotettiin zipiä, saatiin %1 tavua jotka alkavat %2</translation>
    </message>
    <message>
        <source>%1 (%2 bytes: %3)</source>
        <translation>%1 (%2 tavua: %3)</translation>
    </message>
    <message>
        <source>The answer is not a FIT file: %1 bytes starting %2</source>
        <translation>Vastaus ei ole FIT-tiedosto: %1 tavua, alku %2</translation>
    </message>
    <message>
        <source>Server error %1</source>
        <translation>Palvelinvirhe %1</translation>
    </message>
    <message>
        <source>No account email to build a TOTP from.</source>
        <translation>Ei tilin sähköpostia josta muodostaa TOTP.</translation>
    </message>
    <message>
        <source>%1 (%2 bytes of answer)</source>
        <translation>%1 (%2 tavua vastausta)</translation>
    </message>
    <message>
        <source>No watchUserKey in the answer; it carried: %1</source>
        <translation>Vastauksessa ei ollut watchUserKey-kenttää; siinä oli: %1</translation>
    </message>
</context>
<context>
    <name>SuuntoPlusPage</name>
    <message>
        <source>Watch faces</source>
        <translation>Kellotaulut</translation>
    </message>
    <message>
        <source>Guides</source>
        <translation>Oppaat</translation>
    </message>
    <message>
        <source>Sports apps</source>
        <translation>Urheilusovellukset</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>Päivitä</translation>
    </message>
    <message>
        <source>Store</source>
        <translation>Kauppa</translation>
    </message>
    <message>
        <source>SuuntoPlus</source>
        <translation>SuuntoPlus</translation>
    </message>
    <message>
        <source>Connect the watch and pull down to refresh.</source>
        <translation>Yhdistä kello ja päivitä vetämällä alas.</translation>
    </message>
    <message>
        <source>Sign in to the Suunto cloud to see your library.</source>
        <translation>Kirjaudu Suunto-tiliin nähdäksesi kirjastosi.</translation>
    </message>
    <message>
        <source>On the watch</source>
        <translation>Kellossa</translation>
    </message>
    <message>
        <source>Not on the watch</source>
        <translation>Ei kellossa</translation>
    </message>
    <message>
        <source>Install on the watch</source>
        <translation>Asenna kelloon</translation>
    </message>
    <message>
        <source>Remove from the watch</source>
        <translation>Poista kellosta</translation>
    </message>
    <message>
        <source>Remove from library</source>
        <translation>Poista kirjastosta</translation>
    </message>
    <message>
        <source>Reading the watch</source>
        <translation>Luetaan kelloa</translation>
    </message>
    <message>
        <source>On the watch only, not in your library</source>
        <translation>Vain kellossa, ei kirjastossa</translation>
    </message>
    <message>
        <source>In the watch&apos;s list with no file left</source>
        <translation>Kellon listassa, tiedosto poistettu</translation>
    </message>
    <message>
        <source>Remove from the watch&apos;s list</source>
        <translation>Poista kellon listalta</translation>
    </message>
</context>
<context>
    <name>WatchSettingsPage</name>
    <message>
        <source>Refresh the list of watches</source>
        <translation>Päivitä kellojen luettelo</translation>
    </message>
    <message>
        <source>Watch settings</source>
        <translation>Kellon asetukset</translation>
    </message>
    <message>
        <source>Watch</source>
        <translation>Kello</translation>
    </message>
    <message>
        <source>No watch paired</source>
        <translation>Ei paritettua kelloa</translation>
    </message>
    <message>
        <source>connected</source>
        <translation>yhdistetty</translation>
    </message>
    <message>
        <source>not connected</source>
        <translation>ei yhteyttä</translation>
    </message>
    <message>
        <source>The watch keeps hanging up the moment it connects. That is what a watch does when it has forgotten this phone - for instance after a reset, an update, or pairing it with another phone. Remove it in Settings &gt; Bluetooth and pair it again.</source>
        <translation>Kello katkaisee yhteyden heti sen avauduttua. Näin käy, kun kello on unohtanut tämän puhelimen, esimerkiksi nollauksen tai päivityksen jälkeen tai kun se on pariutettu toiseen puhelimeen. Poista kello kohdasta Asetukset &gt; Bluetooth ja pariuta se uudelleen.</translation>
    </message>
    <message>
        <source>Switch watch</source>
        <translation>Vaihda kelloa</translation>
    </message>
    <message>
        <source>%1 (in use)</source>
        <translation>%1 (käytössä)</translation>
    </message>
    <message>
        <source>Change watch</source>
        <translation>Vaihda kello</translation>
    </message>
    <message>
        <source>Pair a watch</source>
        <translation>Parita kello</translation>
    </message>
    <message>
        <source>Paired · Connected</source>
        <translation>Paritettu · Yhdistetty</translation>
    </message>
    <message>
        <source>Paired</source>
        <translation>Paritettu</translation>
    </message>
    <message>
        <source>Not paired - pair it in Settings &gt; Bluetooth first</source>
        <translation>Ei paritettu – parita ensin Asetukset &gt; Bluetooth</translation>
    </message>
    <message>
        <source>No Suunto watch found yet. Make sure the watch is on and nearby, and paired in Settings &gt; Bluetooth.</source>
        <translation>Suunto-kelloa ei ole vielä löytynyt. Varmista, että kello on päällä ja lähellä ja pariutettu kohdassa Asetukset &gt; Bluetooth.</translation>
    </message>
    <message>
        <source>Forget this watch</source>
        <translation>Unohda tämä kello</translation>
    </message>
    <message>
        <source>Forgetting %1</source>
        <translation>Unohdetaan %1</translation>
    </message>
    <message>
        <source>Behaviour</source>
        <translation>Toiminta</translation>
    </message>
    <message>
        <source>Accept notifications on the watch</source>
        <translation>Ota ilmoitukset vastaan kellossa</translation>
    </message>
    <message>
        <source>The setting on the watch itself. Needed before the notification daemon can send anything.</source>
        <translation>Kellon oma asetus. Pitää olla päällä ennen kuin ilmoitusdaemon voi lähettää mitään.</translation>
    </message>
    <message>
        <source>The watch has not said: %1</source>
        <translation>Kello ei ole kertonut: %1</translation>
    </message>
    <message>
        <source>not asked yet</source>
        <translation>ei kysytty vielä</translation>
    </message>
    <message>
        <source>Updating GPS data…</source>
        <translation>Päivitetään GPS-dataa…</translation>
    </message>
    <message>
        <source>Update GPS data</source>
        <translation>Päivitä GPS-data</translation>
    </message>
    <message>
        <source>Downloads the satellite predictions the watch uses to get a fix quickly, and writes them to it. Needs no Suunto account.</source>
        <translation>Lataa satelliittiennusteet joilla kello saa paikannuksen nopeasti, ja kirjoittaa ne kelloon. Ei vaadi Suunto-tiliä.</translation>
    </message>
    <message>
        <source>Sync workouts when the watch connects</source>
        <translation>Synkronoi harjoitukset kun kello yhdistyy</translation>
    </message>
    <message>
        <source>Off by default: a sync is minutes of radio time, and the watch coming into range isn&apos;t always a reason to start one. Health data is not included - the health page has its own action for that.</source>
        <translation>Pois päältä oletuksena: synkronointi on minuutteja radioaikaa, eikä kellon tuleminen kantamaan ole aina syy aloittaa sitä. Terveysdata ei kuulu tähän - sille on oma toiminto terveys-sivulla.</translation>
    </message>
    <message>
        <source>Notifications</source>
        <translation>Ilmoitukset</translation>
    </message>
    <message>
        <source>The notification service is installed. The phone&apos;s own notifications are forwarded to the watch.</source>
        <translation>Ilmoituspalvelu on asennettu. Puhelimen omat ilmoitukset välitetään kelloon.</translation>
    </message>
    <message>
        <source>Forwarding the phone&apos;s notifications to the watch needs a small second package. It cannot be part of this app: seeing another app&apos;s notification needs a connection the sandbox will not relay. This app carries it and the system installs it - you will be asked to confirm.</source>
        <translation>Puhelimen ilmoitusten välittäminen kelloon vaatii pienen toisen paketin. Se ei voi olla osa tätä sovellusta: toisen sovelluksen ilmoituksen näkeminen vaatii yhteyden, jota hiekkalaatikko ei välitä. Tämä sovellus kuljettaa paketin mukanaan ja järjestelmä asentaa sen - sinulta kysytään vahvistus.</translation>
    </message>
    <message>
        <source>Reinstall the service</source>
        <translation>Asenna palvelu uudelleen</translation>
    </message>
    <message>
        <source>Install the service</source>
        <translation>Asenna palvelu</translation>
    </message>
    <message>
        <source>If the install is refused, allow untrusted software in Settings | Untrusted software, then try again.</source>
        <translation>Jos asennus torjutaan, salli epäluotettavat ohjelmat kohdasta Asetukset | Epäluotettavat ohjelmat ja yritä uudelleen.</translation>
    </message>
    <message>
        <source>Send a test notification</source>
        <translation>Lähetä testi-ilmoitus</translation>
    </message>
    <message>
        <source>Notification title</source>
        <translation>Ilmoituksen otsikko</translation>
    </message>
    <message>
        <source>Testi</source>
        <translation>Testi</translation>
    </message>
    <message>
        <source>Notification message</source>
        <translation>Ilmoituksen teksti</translation>
    </message>
    <message>
        <source>Alarivin teksti</source>
        <translation>Alarivin teksti</translation>
    </message>
    <message>
        <source>Category</source>
        <translation>Kategoria</translation>
    </message>
    <message>
        <source>Other</source>
        <translation>Muu</translation>
    </message>
    <message>
        <source>Incoming call</source>
        <translation>Saapuva puhelu</translation>
    </message>
    <message>
        <source>Missed call</source>
        <translation>Vastaamaton puhelu</translation>
    </message>
    <message>
        <source>Social</source>
        <translation>Sosiaalinen</translation>
    </message>
    <message>
        <source>Schedule</source>
        <translation>Kalenteri</translation>
    </message>
    <message>
        <source>Email or message</source>
        <translation>Sähköposti tai viesti</translation>
    </message>
    <message>
        <source>Send to watch</source>
        <translation>Lähetä kelloon</translation>
    </message>
    <message>
        <source>Take it back</source>
        <translation>Poista kellosta</translation>
    </message>
    <message>
        <source>Watch WiFi</source>
        <translation>Kellon wifi</translation>
    </message>
    <message>
        <source>The watch downloads offline maps and GPS predictions over WiFi by itself. The network is stored here and handed to the watch; the passphrase goes into the same vault as the account&apos;s and is never shown again.</source>
        <translation>Kello lataa offline-kartat ja GPS-ennusteet itse wifin yli. Verkko tallennetaan tähän ja välitetään kellolle; salasana menee samaan holviin kuin tilin omat eikä sitä näytetä enää uudelleen.</translation>
    </message>
    <message>
        <source>Stored: %1, with a passphrase</source>
        <translation>Tallennettu: %1, salasanalla</translation>
    </message>
    <message>
        <source>Stored: %1, open network</source>
        <translation>Tallennettu: %1, avoin verkko</translation>
    </message>
    <message>
        <source>Network name (SSID)</source>
        <translation>Verkon nimi (SSID)</translation>
    </message>
    <message>
        <source>Passphrase</source>
        <translation>Salasana</translation>
    </message>
    <message>
        <source>Stored - type to replace</source>
        <translation>Tallennettu - kirjoita korvataksesi</translation>
    </message>
    <message>
        <source>Leave empty for an open network</source>
        <translation>Jätä tyhjäksi avoimelle verkolle</translation>
    </message>
    <message>
        <source>Save the network</source>
        <translation>Tallenna verkko</translation>
    </message>
    <message>
        <source>Talking to the watch…</source>
        <translation>Keskustellaan kellon kanssa…</translation>
    </message>
    <message>
        <source>Send to the watch</source>
        <translation>Lähetä kelloon</translation>
    </message>
    <message>
        <source>Give the watch its cloud credentials</source>
        <translation>Anna kellolle pilvitunnukset</translation>
    </message>
    <message>
        <source>Offline maps for the watch</source>
        <translation>Kellon offline-kartat</translation>
    </message>
    <message>
        <source>Let the watch fetch its weather</source>
        <translation>Anna kellon hakea sää</translation>
    </message>
    <message>
        <source>Read the watch&apos;s weather state</source>
        <translation>Lue kellon säätila</translation>
    </message>
    <message>
        <source>Read the watch&apos;s event log</source>
        <translation>Lue kellon tapahtumaloki</translation>
    </message>
    <message>
        <source>Read the watch&apos;s WiFi state</source>
        <translation>Lue kellon wifin tila</translation>
    </message>
    <message>
        <source>Forget the network</source>
        <translation>Unohda verkko</translation>
    </message>
    <message>
        <source>Update GPS data daily</source>
        <translation>Päivitä GPS-data päivittäin</translation>
    </message>
    <message>
        <source>The first watch sync of each day also refreshes the watch&apos;s satellite predictions, so you never have to do it by hand. Needs no Suunto account.</source>
        <translation>Päivän ensimmäinen kellosynkronointi päivittää samalla kellon satelliittiennusteet, joten sitä ei tarvitse tehdä käsin. Ei vaadi Suunto-tiliä.</translation>
    </message>
    <message>
        <source>Update the weather daily</source>
        <translation>Päivitä sää päivittäin</translation>
    </message>
    <message>
        <source>The first watch sync of each day also asks the watch to fetch a new forecast. The watch does it over its own WiFi, which has to be set up below, and this needs a Suunto account.</source>
        <translation>Päivän ensimmäinen kellosynkronointi pyytää samalla kelloa hakemaan uuden sääennusteen. Kello hakee sen oman WiFinsä kautta, joka pitää määrittää alempana, ja tämä vaatii Suunto-tilin.</translation>
    </message>
</context>
<context>
    <name>WorkoutDetailPage</name>
    <message>
        <source>%1h %2min %3s</source>
        <translation>%1 h %2 min %3 s</translation>
    </message>
    <message>
        <source>%1min %2s</source>
        <translation>%1 min %2 s</translation>
    </message>
    <message>
        <source>Distance</source>
        <translation>Matka</translation>
    </message>
    <message>
        <source>%1 km</source>
        <translation>%1 km</translation>
    </message>
    <message>
        <source>Duration</source>
        <translation>Kesto</translation>
    </message>
    <message>
        <source>Ascent</source>
        <translation>Nousu</translation>
    </message>
    <message>
        <source>%1 m</source>
        <translation>%1 m</translation>
    </message>
    <message>
        <source>Descent</source>
        <translation>Lasku</translation>
    </message>
    <message>
        <source>Avg heart rate</source>
        <translation>Keskisyke</translation>
    </message>
    <message>
        <source>%1 bpm</source>
        <translation>%1 bpm</translation>
    </message>
    <message>
        <source>Max heart rate</source>
        <translation>Maksimisyke</translation>
    </message>
    <message>
        <source>Max speed</source>
        <translation>Huippunopeus</translation>
    </message>
    <message>
        <source>%1 km/h</source>
        <translation>%1 km/h</translation>
    </message>
    <message>
        <source>Energy</source>
        <translation>Energia</translation>
    </message>
    <message>
        <source>%1 kcal</source>
        <translation>%1 kcal</translation>
    </message>
    <message>
        <source>%1 m up</source>
        <translation>nousua %1 m</translation>
    </message>
    <message>
        <source>Steps</source>
        <translation>Askeleet</translation>
    </message>
    <message>
        <source>Peak training effect</source>
        <translation>Harjoitusvaikutus</translation>
    </message>
    <message>
        <source>EPOC</source>
        <translation>EPOC</translation>
    </message>
    <message>
        <source>%1 ml/kg</source>
        <translation>%1 ml/kg</translation>
    </message>
    <message>
        <source>Training load</source>
        <translation>Harjoituskuorma</translation>
    </message>
    <message>
        <source>TSS</source>
        <translation>TSS</translation>
    </message>
    <message>
        <source>Estimated VO2max</source>
        <translation>Arvioitu VO2max</translation>
    </message>
    <message>
        <source>%1 ml/kg/min</source>
        <translation>%1 ml/kg/min</translation>
    </message>
    <message>
        <source>Recovery time</source>
        <translation>Palautumisaika</translation>
    </message>
    <message>
        <source>Fitness age</source>
        <extracomment>As in &quot;your fitness is that of a 39-year-old&quot; - a number of years</extracomment>
        <translation>Kuntoikä</translation>
    </message>
    <message>
        <source>%1 years</source>
        <translation>%1 vuotta</translation>
    </message>
    <message>
        <source>Upload to Suunto</source>
        <translation>Lähetä Suuntoon</translation>
    </message>
    <message>
        <source>Download sample data</source>
        <translation>Lataa näytedata</translation>
    </message>
    <message>
        <source>Download sample data again</source>
        <translation>Lataa näytedata uudelleen</translation>
    </message>
    <message>
        <source>Export the FIT file</source>
        <translation>Vie FIT-tiedosto</translation>
    </message>
    <message>
        <source>Export the SML zip</source>
        <translation>Vie SML-zip</translation>
    </message>
    <message>
        <source>Delete this workout</source>
        <translation>Poista tämä harjoitus</translation>
    </message>
    <message>
        <source>Deleting the phone&apos;s copy</source>
        <translation>Poistetaan puhelimen kopio</translation>
    </message>
    <message>
        <source>%1 · from watch</source>
        <translation>%1 · kellosta</translation>
    </message>
    <message>
        <source>%1 · from Suunto cloud</source>
        <translation>%1 · Suunto-pilvestä</translation>
    </message>
    <message>
        <source>Tap the track to open the area in a map app</source>
        <translation>Napauta jälkeä avataksesi alueen karttasovelluksessa</translation>
    </message>
    <message>
        <source>Laps</source>
        <translation>Kierrokset</translation>
    </message>
    <message>
        <source>Recorded with</source>
        <translation>Tallennettu laitteella</translation>
    </message>
    <message>
        <source>firmware %1</source>
        <translation>ohjelmisto %1</translation>
    </message>
    <message>
        <source>Heart rate zones (bpm)</source>
        <translation>Sykealueet (bpm)</translation>
    </message>
    <message>
        <source>Power zones (W)</source>
        <translation>Tehoalueet (W)</translation>
    </message>
    <message>
        <source>Zone %1</source>
        <extracomment>%1 is a zone number, 1 to 5</extracomment>
        <translation>Alue %1</translation>
    </message>
    <message>
        <source>Hide all recorded fields</source>
        <translation>Piilota kaikki kentät</translation>
    </message>
    <message>
        <source>All recorded fields (%1)</source>
        <translation>Kaikki tallennetut kentät (%1)</translation>
    </message>
</context>
</TS>
