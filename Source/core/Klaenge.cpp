#include "Synth.h"
#include "KlangKorr.h"
namespace ba {
using K = Klang;
static std::vector<Klang> pads()
{
    return {
        K ("Warme Fläche", "Warm").osz (wSaege, 3, 9, .8f).osz (wSaege, 2, 6, .6f, -12).filter (1500, .12f, .5f, .8f, 2.f, .6f).amp (.55f, 1.5f, .85f, 1.4f).lfo (.13f, .25f).fx (.6f, .1f),
        K ("Traumwolke", "Verträumt").osz (wWeich, 3, 8, .9f, 0, wGlas).osz (wOoh, 2, 7, .7f, 12).filter (2600, .08f, .3f, 1.2f, 2.f, .7f).amp (.9f, 2.f, .9f, 2.4f).lfo (.09f, .35f, .9f).fx (.8f, .35f, .15f),
        K ("Glasnebel", "Verträumt").osz (wGlas, 3, 6, .8f, 0, wGlocke).osz (wSinus, 1, 0, .5f, 12).filter (5200, .05f).amp (.7f, 2.f, .8f, 2.6f).lfo (.12f, .4f, .8f, .15f).fx (.7f, .4f, .25f),
        K ("Nordlicht", "Komplex").osz (wDigital, 3, 7, .55f, 0, wAah).osz (wSaege, 3, 11, .5f, -12).filter (1300, .30f, 1.2f, 2.8f, 4.f, .5f).amp (1.1f, 2.f, .9f, 3.f).lfo (.07f, .9f, 1.f, .1f).fx (.8f, .4f, .2f),
        K ("Engelsatem", "Verträumt").osz (wAah, 4, 10, .8f, 0, wOoh).osz (wAah, 2, 8, .4f, 12).filter (3400, .06f).amp (.6f, 1.5f, .9f, 1.8f).lfo (.10f, .3f, .9f, 0, 9).fx (.8f, .4f).mit ([] (K& k) { k.rausch = .035f; }),
        K ("Tiefsee", "Dunkel").osz (wHohl, 2, 6, .8f, -12, wWeich).osz (wSinus, 1, 0, .8f, -12).filter (520, .25f, .6f, 2.f, 3.f, .5f).amp (1.f, 2.f, .9f, 2.6f).lfo (.06f, .8f, .7f).fx (.5f, .45f),
        K ("Sternenstaub", "Komplex").osz (wGlocke, 2, 5, .6f, 12, wDigital).osz (wSaiten, 3, 9, .5f).filter (3800, .15f, .8f, 1.5f, 2.f, .4f).amp (.5f, 2.f, .7f, 2.8f).lfo (.21f, .8f, 1.f, .35f).fx (.9f, .45f, .35f),
        K ("Streichersynth", "Warm").osz (wSaiten, 4, 10, .8f).osz (wSaege, 3, 12, .35f, 12).filter (4200, .05f, .2f, .4f, 1.f, .8f).amp (.35f, 1.f, .9f, .9f).lfo (.2f, .1f, 0, 0, 5).fx (.9f, .15f),
        K ("Kassette", "Lo-Fi").osz (wDreieck, 2, 14, .9f, 0, wWeich).osz (wWeich, 2, 11, .5f, 12).filter (1700, .05f).amp (.25f, 1.f, .8f, .9f).lfo (.65f, .1f, .4f).fx (.6f, .1f).mit ([] (K& k) { k.lp = 11; k.rausch = .05f; k.crush = .12f; k.drift = 9; k.drive = .15f; }),
        K ("Supersaw-Wand", "Groß").osz (wSaege, 7, 22, 1, 0, -1, .9f).osz (wSaege, 5, 18, .6f, 12, -1, 1).filter (5200, .05f, .4f, .3f, 1.f, .7f).amp (.12f, 1.f, .95f, .8f).fx (.4f, .2f).mit ([] (K& k) { k.pump = .35f; }),
        K ("Dunkler Drone", "Dunkel").osz (wSaege, 3, 16, .7f, -12, wDigital).osz (wPuls, 2, 9, .4f, -12).filter (380, .45f, 1.6f, 3.5f, 5.f, .4f).amp (1.2f, 2.f, .9f, 3.f).lfo (.05f, 1.2f, .6f).fx (.5f, .35f, 0, .25f),
        K ("Morgenlicht", "Warm").osz (wPuls, 2, 7, .7f).osz (wDreieck, 2, 6, .7f, 12).filter (1900, .15f, .9f, 1.6f, 3.f, .6f).amp (.7f, 1.5f, .85f, 1.6f).lfo (.16f, .3f, .5f).fx (.7f, .2f),
        K ("Zeitlupe", "Komplex").osz (wSaiten, 3, 7, .6f, 0, wOoh).osz (wGlocke, 1, 0, .28f, 24).filter (1500, .35f, 1.5f, 4.f, 4.f, .6f).amp (1.6f, 2.f, .9f, 4.f).lfo (.045f, .9f, 1.f, .1f).fx (.8f, .5f, .3f),
        K ("Retro-Brass", "Groß").osz (wSaege, 2, 9, .9f).osz (wSaege, 2, 7, .7f, -12).filter (900, .12f, 2.1f, .10f, .8f, .45f).amp (.05f, .8f, .8f, .5f).lfo (.2f, .1f, 0, 0, 6).fx (.5f, .1f, 0, .1f),
        K ("Hauch", "Verträumt").osz (wSinus, 2, 5, .8f, 0, wWeich).osz (wOoh, 2, 8, .4f, 12).filter (2400, .05f).amp (.8f, 1.5f, .9f, 2.f).lfo (.11f, .4f, .6f).fx (.6f, .45f).mit ([] (K& k) { k.rausch = .12f; }),
        K ("Neon-Fläche", "Synthwave").osz (wSaege, 3, 12, .8f).osz (wPuls, 2, 8, .6f, -12).filter (1800, .25f, 1.1f, .6f, 1.6f, .5f).amp (.18f, 1.f, .85f, .9f).lfo (.24f, .3f, .6f).fx (.9f, .2f),
        K ("Rostige Fläche", "Modern").osz (wSaege, 5, 19, .8f, 0, wDigital, .9f).osz (wPuls, 3, 12, .5f, -12).filter (1500, .28f, .9f, 1.1f, 3.f, .5f).amp (.35f, 1.f, .9f, 1.2f).lfo (.11f, .8f, .8f, .12f).fx (.6f, .35f, .15f, .55f).mit ([] (K& k) { k.crush = .05f; k.rausch = .03f; k.pump = .2f; }),
        K ("Kaltes Licht", "Modern").osz (wDigital, 4, 11, .55f, 0, wOoh, .9f).osz (wSaege, 5, 17, .55f, 12, -1, 1).filter (3400, .16f, .7f, .6f, 2.f, .6f).amp (.22f, 1.f, .9f, 1.6f).lfo (.17f, .7f, 1.f).fx (.7f, .45f, .3f, .15f).mit ([] (K& k) { k.pump = .3f; }),
        K ("Zerbrochene Stimmen", "Modern").osz (wAah, 5, 16, .9f, 0, wDigital, .9f).osz (wOoh, 3, 10, .5f, 12).filter (4200, .12f).amp (.06f, .8f, .85f, .9f).lfo (3.1f, .25f, .9f, .22f).fx (.5f, .4f, .35f, .3f).mit ([] (K& k) { k.crush = .09f; }),
        K ("Sanfter Nebel", "Lo-Fi").osz (wWeich, 3, 9, .9f, 0, wOoh, .5f).osz (wDreieck, 2, 7, .5f, -12).filter (1150, .05f, .3f, 1.2f, 2.f, .7f).amp (.5f, 1.5f, .85f, 1.8f).lfo (.10f, .25f, .6f).fx (.7f, .35f).mit ([] (K& k) { k.rausch = .025f; k.drift = 7; }) };
}
static std::vector<Klang> leads()
{
    return {
        K ("Rave-Supersaw", "Rave").osz (wSaege, 7, 28, 1, 0, -1, .9f).osz (wSaege, 7, 24, .55f, 12, -1, 1).filter (7800, .05f, .6f, .002f, .5f, .7f).amp (.004f, .6f, .85f, .22f).fx (.25f, .15f, .15f, .1f).mit ([] (K& k) { k.pump = .25f; }),
        K ("Hoover", "Rave").osz (wSaege, 5, 34, .8f, 0, -1, .7f).osz (wPuls, 3, 26, .8f, -12, -1, .8f).filter (3600, .12f, .7f, .01f, .4f, .6f).amp (.01f, .5f, .9f, .25f).lfo (.9f, .2f, .8f).fx (.9f, .1f, .1f, .2f).mit ([] (K& k) { k.pitchE = -5; k.pitchD = .05f; k.gleit = .09f; }),
        K ("Festival-Lead", "Rave").osz (wSaege, 7, 20, .9f, 0, -1, .8f).osz (wPuls, 3, 12, .6f, 0, -1, .6f).filter (6500, .10f, .8f, .002f, .3f, .6f).amp (.002f, .4f, .8f, .18f).fx (.15f, .12f, .2f, .25f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; k.sub = .15f; }),
        K ("Hardstyle-Screech", "Rave").osz (wSaege, 5, 16, .9f, 0, -1, .5f).osz (wPuls, 1, 0, .5f, 12).filter (1500, .72f, 2.4f, .02f, .35f, .5f).amp (.003f, .4f, .9f, .12f).lfo (5.8f, .35f, .3f).fx (.15f, .05f, .1f, .8f).mit ([] (K& k) { k.mono = true; k.gleit = .06f; }),
        K ("Rave-Orgel", "Rave").osz (wOrgel, 1, 0, .9f).osz (wPuls, 1, 0, .35f, 12).filter (4200, .1f, .7f, .001f, .12f, .4f).amp (.002f, .25f, .55f, .10f).fx (.2f, .1f, .1f, .15f),
        K ("Trance-Lead", "Rave").osz (wSaege, 7, 16, .9f, 0, -1, .9f).osz (wSaege, 3, 9, .4f, 12, -1, .8f).filter (3800, .22f, 1.3f, .002f, .28f, .35f).amp (.003f, .35f, .7f, .25f).fx (.3f, .2f, .35f).mit ([] (K& k) { k.pump = .2f; }),
        K ("Acid-Schrei", "Rave").osz (wSaege, 1, 0, 1).filter (620, .86f, 3.1f, .002f, .22f, .15f, .3f).amp (.002f, .3f, .8f, .08f).fx (.05f, .08f, .2f, .55f).mit ([] (K& k) { k.mono = true; k.gleit = .06f; }),
        K ("Analog-Solo", "Analog").osz (wSaege, 2, 7, .8f, 0, -1, .2f).osz (wPuls, 1, 0, .5f, -12).filter (1900, .25f, 1.5f, .004f, .5f, .45f).amp (.006f, .5f, .85f, .16f).lfo (.3f, .1f, 0, 0, 16).fx (.12f, .15f, .2f, .2f).mit ([] (K& k) { k.mono = true; k.gleit = .08f; }),
        K ("Synthwave-Solo", "Analog").osz (wSaege, 3, 11, .8f).osz (wPuls, 2, 7, .5f, 0).filter (3000, .2f, .9f, .01f, .6f, .6f).amp (.012f, .6f, .85f, .35f).lfo (.3f, .1f, .5f, 0, 14).fx (.5f, .25f, .3f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; }),
        K ("Flötenwind", "Verträumt").osz (wSinus, 1, 0, .9f, 0, wDreieck).osz (wWeich, 2, 5, .35f, 12).filter (3600, .05f).amp (.07f, .5f, .85f, .4f).lfo (.2f, .1f, .5f, 0, 15).fx (.3f, .35f, .25f).mit ([] (K& k) { k.rausch = .10f; k.mono = true; k.gleit = .05f; }),
        K ("Theremin", "Verträumt").osz (wSinus, 1, 0, 1, 0, wWeich).filter (4000, .05f).amp (.09f, .5f, .95f, .5f).lfo (.15f, 0, .4f, 0, 26).fx (.25f, .4f, .2f).mit ([] (K& k) { k.mono = true; k.gleit = .16f; }),
        K ("Traum-Vocal", "Verträumt").osz (wAah, 3, 9, .9f, 0, wOoh).osz (wOoh, 2, 7, .4f, 12).filter (4600, .05f).amp (.05f, .5f, .85f, .5f).lfo (.4f, .15f, .9f, 0, 14).fx (.6f, .35f, .3f).mit ([] (K& k) { k.gleit = .05f; }),
        K ("Mondlicht", "Verträumt").osz (wGlocke, 2, 4, .7f, 0, wGlas).osz (wSinus, 1, 0, .6f).filter (4200, .05f, .4f, .002f, 1.2f, .4f).amp (.02f, 1.6f, .45f, 1.3f).lfo (.15f, .2f, .7f, .1f, 6).fx (.6f, .4f, .4f),
        K ("8-Bit", "Digital").osz (wPuls, 1, 0, 1).filter (9000, .02f).amp (.002f, .3f, .7f, .06f).lfo (.3f, 0, 0, 0, 10).fx (0, .05f, .15f).mit ([] (K& k) { k.pw = .25f; k.crush = .22f; k.drift = 0; }),
        K ("Digital-Kante", "Digital").osz (wDigital, 3, 9, .8f, 0, wPuls).filter (5200, .25f, .9f, .003f, .4f, .5f).fmod (1.6f, 3, .35f, .25f).amp (.004f, .5f, .8f, .2f).lfo (.5f, .3f, .7f).fx (.3f, .15f, .2f, .2f).mit ([] (K& k) { k.mono = true; k.gleit = .04f; }),
        K ("Metal-Lead", "Analog").osz (wSaege, 3, 13, .9f).osz (wSaege, 2, 8, .7f, 7).filter (4200, .15f, .5f, .003f, .4f, .7f).amp (.004f, .5f, .9f, .16f).lfo (.3f, 0, 0, 0, 15).fx (.2f, .15f, .2f, .7f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; }),
        K ("Neon-Sirene", "Modern").osz (wSaege, 5, 22, .9f, 0, -1, .6f).osz (wDigital, 2, 9, .5f, 12).filter (4600, .3f, .9f, .004f, .4f, .6f).amp (.004f, .5f, .9f, .16f).lfo (5.2f, .2f, .3f, 0, 18).fx (.2f, .2f, .25f, .6f).mit ([] (K& k) { k.mono = true; k.gleit = .08f; k.pitchE = 3; k.pitchD = .03f; }),
        K ("Zerhackte Stimme", "Modern").osz (wAah, 3, 12, 1, 0, wOoh, .6f).osz (wPuls, 1, 0, .25f, 12).filter (3800, .2f, .9f, .002f, .18f, .5f).amp (.003f, .3f, .75f, .10f).lfo (.6f, .3f, 1.f).fx (.35f, .25f, .3f, .35f).mit ([] (K& k) { k.crush = .07f; k.gleit = .03f; }),
        K ("Party-Säge", "Modern").osz (wSaege, 7, 26, 1, 0, -1, .8f).osz (wPuls, 3, 14, .6f, 12, -1, .8f).filter (7000, .1f, .7f, .001f, .25f, .6f).amp (.002f, .35f, .8f, .13f).fx (.15f, .15f, .12f, .55f).mit ([] (K& k) { k.pump = .35f; k.pitchE = 5; k.pitchD = .018f; }),
        K ("Digitaler Schrei", "Modern").osz (wDigital, 3, 14, .9f, 0, wSaege, .6f).osz (wSaege, 3, 18, .6f, 0).filter (2100, .55f, 1.9f, .003f, .3f, .5f).amp (.003f, .5f, .9f, .14f).lfo (.7f, .5f, .8f, 0, 12).fx (.15f, .2f, .25f, .9f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; k.crush = .05f; }),
        K ("Techno-Stab", "Rave").osz (wSaege, 5, 17, .9f, 0, -1, .8f).osz (wPuls, 2, 9, .6f, -12).filter (1350, .42f, 2.4f, .001f, .14f, .12f).amp (.001f, .22f, .25f, .20f).lfo (.07f, .7f).fx (.2f, .38f, .28f, .55f).mit ([] (K& k) { k.pump = .4f; }),
        K ("Rave-Sirene", "Rave").osz (wSaege, 3, 14, .8f, 0, -1, .6f).osz (wPuls, 1, 0, .6f, 12).filter (2600, .55f, 1.2f, .05f, .5f, .7f).amp (.02f, .5f, .95f, .25f).lfo (1.1f, .7f, .5f).fx (.3f, .3f, .3f, .5f).mit ([] (K& k) { k.mono = true; k.gleit = .18f; k.pitchE = -7; k.pitchD = .22f; k.pump = .35f; }) };
}
static std::vector<Klang> plucks()
{
    return {
        K ("Trance-Pluck", "Club").osz (wSaege, 5, 13, .9f, 0, -1, .8f).osz (wSaege, 3, 8, .4f, 12).filter (700, .2f, 3.1f, .001f, .16f, .05f).amp (.001f, .35f, .12f, .28f).fx (.25f, .25f, .4f).mit ([] (K& k) { k.pump = .15f; }),
        K ("Deep-House-Akkord", "Club").osz (wSaege, 2, 6, .7f).osz (wDreieck, 1, 0, .7f, -12).filter (600, .2f, 2.f, .002f, .22f, .1f).amp (.002f, .45f, .15f, .3f).fx (.35f, .3f, .35f, .1f),
        K ("Future-Stab", "Club").osz (wSaege, 7, 20, .9f, 0, -1, .9f).osz (wPuls, 2, 9, .4f, 12).filter (1800, .1f, 1.9f, .001f, .25f, .25f).amp (.001f, .4f, .4f, .2f).fx (.3f, .2f, .15f, .15f).mit ([] (K& k) { k.pump = .4f; }),
        K ("Kalimba", "Sanft").osz (wSinus, 1, 0, 1).filter (6000, .02f).fmod (1.5f, 5.02f, .06f).amp (.001f, .9f, 0, .7f).fx (.2f, .3f, .3f).mit ([] (K& k) { k.klick = .12f; }),
        K ("Marimba", "Sanft").osz (wSinus, 1, 0, 1).filter (3800, .02f).fmod (1.9f, 4, .035f).amp (.001f, .5f, 0, .4f).fx (.15f, .25f, .2f).mit ([] (K& k) { k.klick = .06f; }),
        K ("Glasglocke", "Sanft").osz (wSinus, 1, 0, .9f).osz (wGlocke, 1, 0, .4f, 12).filter (8500, .02f).fmod (2.4f, 3.5f, .9f, .1f).amp (.001f, 2.2f, 0, 1.8f).fx (.4f, .45f, .45f),
        K ("Digitalpiano", "Sanft").osz (wSinus, 2, 4, 1).filter (6000, .02f).fmod (1.5f, 14, .10f, .05f).amp (.001f, 1.6f, .1f, .5f).lfo (4.6f, 0, 0, .14f).fx (.5f, .25f, .15f).mit ([] (K& k) { k.sub = .12f; }),
        K ("Tropical", "Club").osz (wDreieck, 2, 6, .8f, 0, wHohl).osz (wSinus, 1, 0, .4f, 12).filter (2600, .1f, 1.4f, .001f, .12f, .15f).amp (.001f, .3f, .05f, .22f).fx (.2f, .3f, .3f).mit ([] (K& k) { k.klick = .10f; }),
        K ("Harfennebel", "Verträumt").osz (wWeich, 2, 5, .9f, 0, wGlas).osz (wDreieck, 1, 0, .3f, 12).filter (3600, .05f, 1.f, .001f, .5f, .15f).amp (.002f, 1.4f, 0, 1.4f).lfo (.2f, .1f, .8f).fx (.6f, .45f, .45f),
        K ("Spieluhr", "Verträumt").osz (wGlocke, 1, 0, .9f, 12).filter (9000, .02f).fmod (.8f, 7.1f, .12f).amp (.001f, 1.3f, 0, 1.1f).fx (.3f, .45f, .4f).mit ([] (K& k) { k.klick = .05f; k.drift = 2.5f; }),
        K ("Lo-Fi-Zupfer", "Lo-Fi").osz (wDreieck, 2, 11, .9f, 0, wWeich).filter (1800, .1f, 1.f, .001f, .2f, .2f).amp (.002f, .6f, .1f, .35f).lfo (.7f, 0, .3f).fx (.4f, .2f, .25f).mit ([] (K& k) { k.lp = 10; k.rausch = .04f; k.crush = .14f; }),
        K ("Synthwave-Zupfer", "Retro").osz (wSaege, 2, 8, .8f).osz (wPuls, 1, 0, .5f, -12).filter (900, .3f, 2.4f, .001f, .2f, .12f).amp (.001f, .4f, .2f, .25f).fx (.5f, .2f, .35f),
        K ("Eisglas", "Modern").osz (wDigital, 2, 5, .8f, 0, wGlas).osz (wSaege, 3, 9, .3f, 12).filter (2600, .25f, 1.7f, .001f, .16f, .15f).fmod (1.4f, 3, .06f).amp (.001f, .5f, .12f, .45f).fx (.35f, .35f, .45f, .2f),
        K ("Rostzupfer", "Modern").osz (wSaege, 3, 14, .9f, 0, -1, .7f).osz (wPuls, 2, 9, .6f, -12).filter (800, .35f, 2.6f, .001f, .13f, .08f).amp (.001f, .3f, .2f, .16f).fx (.2f, .15f, .3f, .75f).mit ([] (K& k) { k.crush = .05f; }),
        K ("Zerbrochene Spieluhr", "Modern").osz (wGlocke, 2, 7, .9f, 12, wDigital).filter (7000, .05f).fmod (1.6f, 5.3f, .10f).amp (.001f, 1.1f, 0, .9f).fx (.3f, .4f, .45f, .25f).mit ([] (K& k) { k.crush = .12f; k.lp = 14; k.drift = 7; }),
        K ("Dub-Akkord", "Club").osz (wSaege, 3, 12, .9f, 0, -1, .7f).osz (wDreieck, 2, 6, .5f, -12).filter (720, .35f, 1.7f, .001f, .20f, .1f).amp (.001f, .3f, .12f, .35f).lfo (.05f, .8f).fx (.3f, .55f, .55f, .2f).mit ([] (K& k) { k.pump = .3f; }),
        K ("Samttasten", "Lo-Fi").osz (wSinus, 2, 5, .9f).osz (wDreieck, 1, 0, .35f, 12).filter (1500, .05f, .7f, .002f, .35f, .3f).amp (.004f, .9f, .15f, .7f).lfo (.35f, .15f, .4f).fx (.6f, .3f, .18f).mit ([] (K& k) { k.rausch = .012f; k.drift = 7; }) };
}
static std::vector<Klang> arps()
{
    return {
        K ("Analog-Sequenz", "Klassisch").osz (wSaege, 2, 7, .9f).osz (wPuls, 1, 0, .4f, -12).filter (850, .32f, 2.f, .001f, .14f, .15f).amp (.001f, .25f, .3f, .12f).lfo (.05f, 1.f).fx (.3f, .2f, .4f),
        K ("Trance-Arp", "Club").osz (wSaege, 5, 13, .9f, 0, -1, .9f).filter (1100, .25f, 2.4f, .001f, .15f, .15f).amp (.001f, .25f, .35f, .18f).lfo (.06f, .8f).fx (.25f, .25f, .45f).mit ([] (K& k) { k.pump = .25f; }),
        K ("Acid 303", "Club").osz (wSaege, 1, 0, 1).filter (320, .88f, 3.4f, .001f, .16f, .05f, .2f).amp (.001f, .25f, .6f, .05f).lfo (.04f, 1.2f).fx (0, .1f, .25f, .45f).mit ([] (K& k) { k.gleit = .035f; }),
        K ("Kristall", "Verträumt").osz (wGlas, 2, 4, .8f, 12, wGlocke).osz (wSinus, 1, 0, .6f).filter (6500, .05f).amp (.001f, .7f, 0, .7f).lfo (.15f, .2f, .8f).fx (.5f, .4f, .45f),
        K ("Perlen", "Verträumt").osz (wSinus, 1, 0, 1).filter (5000, .02f).fmod (1.1f, 2, .10f).amp (.002f, .5f, 0, .5f).fx (.4f, .4f, .4f),
        K ("Synthwave-Arp", "Retro").osz (wPuls, 2, 6, .9f).osz (wSaege, 1, 0, .4f, 12).filter (1300, .28f, 1.9f, .001f, .16f, .2f).amp (.001f, .25f, .35f, .14f).lfo (.09f, .7f, .7f).fx (.7f, .2f, .35f),
        K ("Weiches Pizz", "Sanft").osz (wWeich, 2, 5, .9f).filter (2200, .05f, 1.f, .001f, .12f, .2f).amp (.002f, .3f, .05f, .25f).fx (.4f, .3f, .3f),
        K ("8-Bit-Arp", "Digital").osz (wPuls, 1, 0, 1).filter (10000, .02f).amp (.001f, .15f, .5f, .04f).fx (0, .05f, .2f).mit ([] (K& k) { k.pw = .125f; k.crush = .2f; k.drift = 0; }),
        K ("FM-Digital", "Digital").osz (wSinus, 2, 4, 1).filter (8000, .02f).fmod (2.6f, 2.01f, .14f, .1f).amp (.001f, .35f, .2f, .16f).lfo (.07f, .3f).fx (.3f, .25f, .35f),
        K ("Nebel-Arp", "Verträumt").osz (wOoh, 2, 7, .8f, 0, wGlas).osz (wSaiten, 2, 8, .25f, 12).filter (2600, .15f, .9f, .01f, .4f, .3f).amp (.02f, .7f, .2f, .9f).lfo (.12f, .4f, .9f).fx (.7f, .5f, .45f),
        K ("Dunkler Puls", "Dunkel").osz (wSaege, 2, 9, .8f, -12).osz (wPuls, 1, 0, .5f, -12).filter (420, .4f, 1.8f, .001f, .15f, .1f).amp (.001f, .22f, .4f, .10f).lfo (.04f, 1.1f).fx (.25f, .2f, .25f, .3f),
        K ("Sonar", "Dunkel").osz (wSinus, 1, 0, 1, 0, wHohl).filter (2200, .5f, .8f, .001f, .3f, .1f).amp (.001f, .5f, 0, .6f).lfo (.08f, .7f, .8f).fx (.3f, .5f, .5f),
        K ("Acid-Säure", "Club").osz (wSaege, 1, 0, 1).filter (360, .9f, 3.4f, .001f, .16f, .06f, .3f).amp (.001f, .3f, .6f, .05f).lfo (.045f, 1.1f).fx (0, .10f, .22f, .75f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; k.pump = .2f; }) };
}
static std::vector<Klang> baesse()
{
    return {
        K ("Reiner Sub", "Tief").osz (wSinus, 1, 0, 1).filter (900, .02f).amp (.006f, .5f, .95f, .10f).fx (0).mit ([] (K& k) { k.mono = true; k.gleit = .04f; k.drift = 0; }),
        K ("808", "Tief").osz (wSinus, 1, 0, 1).filter (2200, .02f).amp (.002f, 2.6f, .25f, .25f).fx (0, 0, 0, .35f).mit ([] (K& k) { k.mono = true; k.gleit = .09f; k.pitchE = 14; k.pitchD = .022f; k.klick = .08f; k.drift = 0; }),
        K ("Analog-Bass", "Analog").osz (wSaege, 1, 0, .8f).osz (wPuls, 1, 0, .5f).filter (420, .2f, 1.9f, .002f, .25f, .25f).amp (.003f, .4f, .8f, .09f).fx (0, 0, 0, .15f).mit ([] (K& k) { k.mono = true; k.gleit = .03f; k.sub = .5f; }),
        K ("Reese", "Club").osz (wSaege, 3, 26, .9f, 0, -1, .5f).filter (620, .15f, .4f, .01f, .5f, .7f).amp (.008f, .5f, .95f, .14f).lfo (.21f, .5f).fx (.35f, 0, 0, .3f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; k.sub = .7f; }),
        K ("Acid-Bass", "Club").osz (wSaege, 1, 0, 1).filter (240, .85f, 3.3f, .001f, .18f, .05f, .2f).amp (.002f, .3f, .7f, .06f).fx (0, .03f, .1f, .4f).mit ([] (K& k) { k.mono = true; k.gleit = .05f; k.sub = .25f; }),
        K ("Synthwave-Bass", "Retro").osz (wSaege, 2, 7, .8f, 0, -1, .3f).osz (wPuls, 1, 0, .5f, 0).filter (500, .3f, 2.2f, .001f, .18f, .15f).amp (.002f, .3f, .55f, .08f).fx (.15f, 0, 0, .15f).mit ([] (K& k) { k.sub = .45f; }),
        K ("Wobble", "Club").osz (wSaege, 3, 14, .8f, 0, -1, .4f).osz (wPuls, 1, 0, .5f, 0).filter (700, .5f, 0, .001f, .3f, 1).amp (.004f, .5f, .95f, .10f).lfo (4.f, 1.9f).fx (.1f, 0, 0, .6f).mit ([] (K& k) { k.mono = true; k.sub = .7f; }),
        K ("FM-Bass", "Digital").osz (wSinus, 1, 0, 1).filter (4200, .05f).fmod (3.2f, 1, .16f, .15f).amp (.001f, .5f, .55f, .10f).fx (.05f, 0, 0, .1f).mit ([] (K& k) { k.sub = .3f; }),
        K ("House-Orgelbass", "Club").osz (wOrgel, 1, 0, .9f).filter (900, .1f, 1.2f, .001f, .10f, .3f).amp (.002f, .25f, .5f, .07f).fx (0).mit ([] (K& k) { k.sub = .4f; }),
        K ("Verzerrt", "Hart").osz (wSaege, 2, 9, .9f, 0, -1, .2f).osz (wPuls, 1, 0, .6f, 12).filter (1500, .2f, .9f, .001f, .2f, .5f).amp (.002f, .4f, .9f, .07f).fx (.05f, 0, 0, 1).mit ([] (K& k) { k.mono = true; k.sub = .8f; }),
        K ("Weicher Dreieck", "Tief").osz (wDreieck, 1, 0, 1).filter (1200, .05f, .6f, .002f, .2f, .4f).amp (.006f, .5f, .85f, .12f).fx (0).mit ([] (K& k) { k.mono = true; k.gleit = .03f; k.sub = .3f; }),
        K ("Growl", "Hart").osz (wAah, 3, 12, .9f, 0, wDigital, .4f).filter (1300, .4f, .7f, .01f, .3f, .7f).fmod (1.8f, 1, .3f, .7f).amp (.004f, .5f, .95f, .08f).lfo (3.f, 1.f, 1.f).fx (.15f, 0, 0, .7f).mit ([] (K& k) { k.mono = true; k.sub = .8f; }),
        K ("Drop-Bass", "Modern").osz (wSaege, 3, 18, .9f, 0, wDigital, .3f).osz (wPuls, 2, 11, .7f, 0).filter (900, .3f, 1.5f, .001f, .22f, .5f).amp (.001f, .5f, .92f, .07f).lfo (.3f, .4f, .7f).fx (.05f, 0, 0, .9f).mit ([] (K& k) { k.mono = true; k.sub = 1.f; k.pitchE = 7; k.pitchD = .015f; }),
        K ("Zerr-Reese", "Modern").osz (wSaege, 5, 32, .9f, 0, -1, .5f).osz (wSaege, 2, 20, .5f, 12).filter (1100, .22f, .5f, .01f, .6f, .8f).amp (.004f, .5f, .95f, .10f).lfo (.35f, .9f).fx (.2f, 0, 0, .8f).mit ([] (K& k) { k.mono = true; k.gleit = .04f; k.sub = .9f; }),
        K ("Glitch-808", "Modern").osz (wSinus, 1, 0, 1, 0, wDigital).filter (3000, .05f, .8f, .001f, .15f, .3f).amp (.001f, 1.6f, .4f, .16f).lfo (.2f, 0, .35f).fx (0, 0, 0, .8f).mit ([] (K& k) { k.mono = true; k.gleit = .07f; k.pitchE = 17; k.pitchD = .018f; k.klick = .12f; k.crush = .04f; }),
        K ("Grollen", "Techno").osz (wSinus, 1, 0, 1, 0, wHohl, .3f).osz (wSaege, 2, 11, .30f, 0).filter (190, .15f, .6f, .004f, .12f, .4f).amp (.012f, .3f, .85f, .10f).lfo (.09f, .35f).fx (0, .16f, 0, .75f).mit ([] (K& k) { k.mono = true; k.sub = 1.f; k.pump = .75f; k.drift = 2; }),
        K ("Hammer-Bass", "Techno").osz (wSaege, 3, 12, .9f, 0, -1, .2f).osz (wPuls, 1, 0, .7f, 0).filter (780, .32f, 2.f, .001f, .13f, .3f).amp (.001f, .3f, .85f, .05f).fx (0, .04f, 0, 1.f).mit ([] (K& k) { k.mono = true; k.sub = 1.f; k.pump = .55f; k.pitchE = 5; k.pitchD = .012f; }),
        K ("Rave-Donk", "Rave").osz (wSinus, 1, 0, 1).filter (3600, .08f).fmod (4.2f, 2, .05f, .10f).amp (.001f, .20f, .35f, .05f).fx (0, .05f, 0, .45f).mit ([] (K& k) { k.mono = true; k.sub = .7f; k.pump = .3f; k.pitchE = 12; k.pitchD = .018f; }),
        K ("Wattebass", "Lo-Fi").osz (wSinus, 1, 0, 1, 0, wDreieck, .4f).filter (520, .02f, .3f, .003f, .2f, .6f).amp (.010f, .6f, .75f, .16f).fx (0, 0, 0, .08f).mit ([] (K& k) { k.mono = true; k.gleit = .03f; k.sub = .4f; k.drift = 5; }) };
}
// Pulses: rhythmische Synths fuer modernen Metalcore und Verwandtes. Kurz, dicht, mit Biss, gern leicht zerstoert
static std::vector<Klang> pulses()
{
    return {
        K ("Neon-Puls", "Modern").osz (wSaege, 5, 15, .9f, 0, -1, .8f).osz (wPuls, 2, 8, .6f, -12).filter (950, .3f, 2.3f, .001f, .11f, .16f).amp (.001f, .22f, .45f, .07f).lfo (.05f, .9f).fx (.2f, .12f, .22f, .45f).mit ([] (K& k) { k.pump = .2f; }),
        K ("Rostpuls", "Hart").osz (wSaege, 3, 17, .9f, 0, wDigital, .7f).osz (wSaege, 2, 12, .7f, -12).filter (1300, .35f, 1.8f, .001f, .12f, .3f).amp (.001f, .25f, .65f, .05f).lfo (.09f, .8f, .8f).fx (.1f, .08f, .12f, 1.f).mit ([] (K& k) { k.crush = .07f; }),
        K ("Stahlgitter", "Hart").osz (wPuls, 3, 13, .9f, 0, -1, .8f).osz (wSaege, 2, 9, .6f, 7).filter (1700, .3f, 1.6f, .001f, .09f, .25f).amp (.001f, .18f, .55f, .04f).lfo (.07f, .7f, .8f).fx (.1f, .1f, .16f, .85f),
        K ("Glasfaser", "Kalt").osz (wDigital, 2, 7, .9f, 0, wGlas, .8f).osz (wSaege, 3, 11, .35f, 12).filter (2300, .22f, 1.6f, .001f, .10f, .2f).fmod (1.8f, 3, .05f, .05f).amp (.001f, .2f, .3f, .12f).lfo (.06f, .8f, .9f).fx (.35f, .25f, .4f, .15f),
        K ("Digitalregen", "Kalt").osz (wGlocke, 2, 6, .7f, 0, wDigital, .9f).osz (wPuls, 2, 7, .4f, 0).filter (3400, .2f, 1.1f, .001f, .09f, .25f).amp (.001f, .16f, .25f, .14f).lfo (.05f, .9f, 1.f).fx (.4f, .3f, .45f, .1f).mit ([] (K& k) { k.crush = .06f; }),
        K ("Vocoder-Puls", "Modern").osz (wAah, 4, 13, 1, 0, wOoh, .8f).osz (wSaege, 3, 12, .45f, -12).filter (2600, .25f, 1.2f, .001f, .12f, .4f).amp (.002f, .2f, .6f, .06f).lfo (.12f, .4f, 1.f).fx (.25f, .15f, .25f, .5f),
        K ("Arena-Säge", "Groß").osz (wSaege, 7, 24, 1, 0, -1, .95f).osz (wSaege, 5, 18, .5f, 12, -1, 1).filter (3600, .12f, 1.3f, .001f, .15f, .4f).amp (.001f, .25f, .7f, .08f).lfo (.05f, .6f).fx (.2f, .18f, .15f, .4f).mit ([] (K& k) { k.pump = .4f; }),
        K ("Herzmaschine", "Dunkel").osz (wHohl, 2, 8, .9f, -12, wSaege, .4f).osz (wSinus, 1, 0, .8f, -12).filter (420, .4f, 2.f, .001f, .13f, .15f).amp (.001f, .25f, .4f, .07f).lfo (.04f, 1.f, .6f).fx (.15f, .15f, .2f, .35f).mit ([] (K& k) { k.klick = .08f; }),
        K ("Schwarzer Motor", "Dunkel").osz (wSaege, 3, 14, .9f, -12, -1, .5f).osz (wPuls, 2, 10, .7f, -12).filter (520, .45f, 2.2f, .001f, .10f, .15f).amp (.001f, .2f, .55f, .05f).lfo (.045f, 1.2f).fx (.1f, .08f, .15f, .7f).mit ([] (K& k) { k.sub = .3f; }),
        K ("Säure-Puls", "Hart").osz (wSaege, 1, 0, 1).osz (wPuls, 1, 0, .5f, -12).filter (420, .84f, 3.1f, .001f, .11f, .08f, .3f).amp (.001f, .2f, .6f, .04f).lfo (.05f, 1.1f).fx (.05f, .08f, .2f, .75f).mit ([] (K& k) { k.gleit = .025f; }),
        K ("Glitch", "Kalt").osz (wPuls, 2, 9, .9f, 0, -1, .9f).osz (wDigital, 1, 0, .6f, 12).filter (5200, .1f, .8f, .001f, .06f, .3f).amp (.001f, .10f, .4f, .03f).lfo (6.f, .3f, .9f).fx (.05f, .12f, .35f, .4f).mit ([] (K& k) { k.pw = .2f; k.crush = .26f; }),
        K ("Synthwave-Motor", "Retro").osz (wSaege, 2, 8, .9f, 0, -1, .5f).osz (wPuls, 2, 6, .6f, -12).filter (780, .3f, 2.1f, .001f, .15f, .18f).amp (.001f, .25f, .45f, .09f).lfo (.05f, .9f).fx (.45f, .15f, .3f, .2f),
        K ("Gebrochenes Herz", "Kalt").osz (wWeich, 3, 9, .9f, 0, wOoh, .8f).osz (wGlas, 2, 5, .5f, 12).filter (1900, .15f, 1.5f, .001f, .16f, .25f).amp (.002f, .3f, .35f, .2f).lfo (.08f, .5f, .9f).fx (.6f, .4f, .45f).mit ([] (K& k) { k.pump = .3f; k.lp = 6; }),
        K ("Rave-Hammer", "Hart").osz (wSaege, 7, 30, 1, 0, -1, .8f).osz (wPuls, 3, 20, .8f, -12, -1, .7f).filter (2900, .2f, 1.5f, .001f, .10f, .35f).amp (.001f, .16f, .6f, .05f).fx (.15f, .12f, .1f, .8f).mit ([] (K& k) { k.pump = .45f; k.pitchE = 4; k.pitchD = .016f; }) };
}
static std::vector<Klang> orgeln()
{
    auto o = [] (const char* n, const char* k, float cut, float drive, float perc, float klick, float rot) { Klang x (n, k); x.osz (wOrgel, 1, 0, .8f).osz (wSinus, 1, 0, .5f, -12); x.filter (cut, .03f, 0, .001f, .1f, 1, .2f).amp (.004f, .1f, 1, .06f); x.cho = 0; x.drive = drive; x.perc = perc; x.klick = klick; x.rotor = rot; x.drift = 1; return x; };
    std::vector<Klang> v { o ("Gospel", "Klassisch", 5200, .10f, 0, .10f, 1), o ("Rock-Orgel", "Klassisch", 6500, .65f, .12f, .16f, 1), o ("Jazz-Percussion", "Klassisch", 2600, 0, .38f, .12f, .9f), o ("Sanfte Orgel", "Ruhig", 1300, 0, 0, .03f, .8f) };
    v.push_back (Klang ("Kirchenorgel", "Groß").osz (wOrgel, 2, 4, .8f).osz (wHohl, 2, 5, .5f, 12).filter (6500, .02f, 0, .01f, .1f, 1).amp (.05f, .1f, 1, .35f).fx (.35f, .6f)); v.push_back (Klang ("Kombo-Orgel", "Retro").osz (wPuls, 1, 0, .6f).osz (wSaege, 1, 0, .35f, 12).filter (4500, .05f).amp (.004f, .1f, 1, .05f).lfo (6.2f, 0, 0, .10f, 14).fx (.35f, .1f)); v.push_back (Klang ("Harmonium", "Ruhig").osz (wHohl, 3, 7, .8f).osz (wSaiten, 1, 0, .3f, 12).filter (2800, .05f).amp (.12f, .2f, .95f, .25f).lfo (.4f, .1f, 0, .06f).fx (.3f, .25f)); return v;
}
const std::vector<Klang>& klaenge (int inst)
{
    static const std::vector<std::vector<Klang>> A = [] { std::vector<std::vector<Klang>> a { pads(), leads(), plucks(), arps(), baesse(), orgeln(), pulses() }; for (size_t i = 0; i < a.size(); ++i) for (size_t j = 0; j < a[i].size(); ++j) a[i][j].gain *= kKlangKorr[i][j]; return a; }();
    return A[(size_t) ba::mn (6, ba::mx (0, inst - iPad))];
}
} // namespace ba
