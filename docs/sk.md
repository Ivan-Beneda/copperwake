# Copperwake po slovensky

Pip nesie v obálke posledný lúč rána. Tvojím cieľom je doručiť ho na Korunu slnka. Čakajú ťa štyri zastávky nad oblakmi, dve hádanky a odbočky ku skrytým úlomkom.

![Pip s rozprestretými krídlami pri letovom kruhu](flight.webp)

## Prvý let

Rozbaľ celý balík pre Windows a spusti **Copperwake.exe**. Jazyk sa dá v ponuke zmeniť klávesom **L**. Vyber **Vydať sa na cestu** a potom **Vziať zásielku**.

| Činnosť | Klávesnica a myš | Ovládač |
| --- | --- | --- |
| Pohyb podľa smeru kamery | W A S D | Ľavá páčka |
| Rozhliadnutie | Myš alebo šípky | Pravá páčka |
| Kamera v smere letu | C | RB |
| Skok, podržaním plachtenie | Medzerník | A |
| Použiť zariadenie | E | X |
| Návrat na bezpečnú plošinu | R | LB |
| Letový denník alebo plán trate | Tab | View |
| Väčšie písmo v hre | T | Nastavenia |
| Fotorežim | P | Krížový ovládač nahor |
| Prestávka | Esc | Menu |

Na prvé krátke skoky stačí ťuknúť do medzerníka. Pri dlhej medzere sa rozbehni až k okraju a po odraze drž medzerník. Pip roztiahne krídla. Keď pod ním uvidíš tyrkysovú značku, pusti medzerník a pristaň. Plošiny so svietiacimi šípkami ťa vynesú vyššie.

Po páde sa Pip vráti na poslednú bezpečnú plošinu. V nastaveniach si môžeš zapnúť pomoc pri pristávaní, stíšiť hudbu a zvuky, zmeniť rýchlosť kamery alebo obmedziť jej pohyb.

## Štyri zastávky

1. **Ranná pošta** — pristúp k majáku a rozsvieť ho klávesom E. Z oblakov vystúpi most.
2. **Záhrada zvoncov** — postav sa na správny zvonček a stlač E. Čísla hore ukazujú poradie tónov.
3. **Hviezdne hodiny** — zoraď značky nahor. Klávesmi A a D vyberieš prstenec. Klávesom E otočíš súčasne dva prstence. Kláves H ti poradí, R vráti pôvodné nastavenie a Esc ťa pustí od hodín.
4. **Koruna slnka** — preleť ponad poslednú priepasť a doruč zásielku.

V letovom denníku sú zobrazené všetky úlomky a kruhy. Ružové úlomky ležia mimo hlavnej cesty. Na osobitné zakončenie potrebuješ pri jedinom doručení všetkých 20 úlomkov aj tri kruhy.

## Poštové trate

Na úvodnej obrazovke si môžeš rovno vybrať jednu zo štyroch krátkych zásielok. Lei vezieš stuhu do hniezda, Teovi srdce zvona, Ine koliesko do hodín a Zore list pre hviezdu.

![Poštová trať s lietajúcou obálkou](post-run.webp)

Kláves **C** alebo tlačidlo **RB** ťa natočí k obálke. Pristaň v kruhu pod ňou a na okamih sa zastav v strede. Pri dlhom lete preleť najskôr svietiacim kruhom. Klávesom **Tab** otvoríš plán trate. Po páde alebo stlačení **R** začneš pri poslednej pečiatke, aj keď je na pohyblivej plošine.

| Trať | Pečiatky | Čas na zlato |
| --- | ---: | ---: |
| Vtáčia skratka | 4 | 12 s |
| Tichý zvon | 5 | 15 s |
| Stratená minúta | 7 | 20 s |
| List pre hviezdu | 7 | 22 s |

Za každé doručenie máš medenú pečať, za let bez návratov striebornú. Ak zvládneš čistý let v uvedenom čase, dostaneš zlatú. Čas let neukončí. Rekordy a pečate zostanú v pamäti až do zavretia hry. Uložená cesta a časy Nočnej pošty zostanú nedotknuté.

Po čistom lete zvoľ **Predbehni lastovičku**. Papierový vtáčik zopakuje tvoj najrýchlejší let bez návratov. Pri každej pečiatke uvidíš náskok alebo stratu. Kláves **G** alebo tlačidlo **Y** vtáčika skryje, medzičasy ostanú.

## Nočná pošta

Po prvom doručení sa odomkne nočný let. Máš 90 sekúnd, rýchlejšie plošiny a iné hádanky. Každý ružový úlomok pridá štyri sekundy. Ak minieš povinný kruh, Pip sa vráti na poslednú bezpečnú plošinu. Nočný let má samostatný rekord a zachová ti rozpracovanú dennú cestu.

## Fotorežim a ukladanie

Stlač P počas letu. Čas sa zastaví. Myšou alebo klávesmi WASD otočíš kameru. Koliesko, Q a E menia priblíženie. R obnoví pôvodný pohľad a H skryje ovládanie. Enter uloží čistý obrázok PNG. Do hry sa vrátiš cez P alebo Esc.

Denná cesta sa ukladá lokálne. Pri ďalšom spustení zvoľ **Pokračovať**. Uloženú hru nájdeš v priečinku hry `Saved/SaveGames`, fotografie v `Saved/Screenshots/Windows`. Balík pre Windows zvyčajne používa `%LOCALAPPDATA%/Copperwake`.

## Zostavenie a overenie hry

Potrebuješ Unreal Engine 5.9, nástroje Visual C++ pre x64 a Windows SDK. V PowerShelli prejdi do koreňového priečinka projektu. Uprav cestu k enginu a použi nový výstupný priečinok.

```powershell
$ue = 'D:\EpicGames\UE_5.9'
$build = Join-Path $PWD 'dist-win/prvy'
$zip = Join-Path $PWD 'dist-win/Copperwake-Win64.zip'
./Tests/Run.ps1
./Scripts/Build.ps1 -Unreal $ue -Out $build -Cores 4
./Tests/Win64.ps1 -Package $build -Mode Rules
./Tests/Win64.ps1 -Package $build -Mode Keys
./Scripts/Archive.ps1 -Package $build -Zip $zip
```

Skript pri balení overí každý súbor podľa odtlačku SHA-256. Rozbaľ hotový ZIP do nového priečinka. V príkazoch s `Win64.ps1` potom nahraď `$build` cestou k priečinku s rozbaleným súborom `Copperwake.exe`.

Prvý test preverí priechod hrou bez zobrazovania grafiky. Druhý potrebuje Direct3D 11 a overí ponuky, ukladanie, kameru aj simulované stlačenia tlačidiel. Oba testy majú samostatný priečinok na ukladanie. [Podrobný postup a nahrávanie hry](build.md) sú v angličtine.

[Späť na prehľad](../README.md)
