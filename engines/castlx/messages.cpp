/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "castlx/castlx.h"

namespace Castlx {

/**
 * @brief Texts and menu names of the messages, grouped by room
 */
void CastlxEngine::initMessages() {
	// Messages used in all rooms
	_txtNothingHappens.init(35, Common::String("L'utilisation de cet objet ne d\xE9""clenche rien de sp\xE9""cial."), Common::String("RIEN"));
	_txtTooManyObjects.init(42, Common::String("Vous ne pouvez pas r\xE9""cup\xE9""rer cet objet, $vous en transportez trop. $D\xE9""posez les objets superflus dans la poubelle de la cuisine."), Common::String("RIEN"));

	// Room 00: age check
	_r00InfoAgeQuestion.init(28, Common::String("$  Avant de commencer vous $devez nous pr\xE9""ciser si vous$   avez plus de 18 ans ?$$    (O) Oui     (N) Non$"), Common::String(" "));
	_r00InfoTooYoung.init(40, Common::String("$ D\xE9""sol\xE9"" vous n'avez pas l'\xE2""ge requis $        pour jouer \xE0"" CASTL'X$"), Common::String(" "));

	// Room 01: gate
	_r01LookStatue.init(30, Common::String("Il s'agit d'un bronze massif."), Common::String("STATUE"));
	_r01LookBust.init(30, Common::String("On dirait que les pointes sont moins oxyd\xE9""es que le reste de la statue."), Common::String("POITRINE"));
	_r01UseNipple.init(0, Common::String(""), Common::String("TETON"));
	_r01LookGate.init(30, Common::String("Il fait bien trop noir pour s'aventurer dans l'all\xE9""e. N'oubliez pas que le panneau sur la grille mentionnait 'ATTENTION AUX PIEGES'."), Common::String("PORTE"));
	_r01ExitGate.init(0, Common::String(""), Common::String("PORTE"));
	_r01LookHouse.init(30, Common::String("A priori, cette demeure semble d\xE9""serte."), Common::String("MAISON"));
	_r01LookAlley.init(20, Common::String("Une all\xE9""e bien trac\xE9""e et remplie de gravillons."), Common::String("ALLEE"));
	_r01LookLawn.init(30, Common::String("Le gazon ne semble pas avoir \xE9""t\xE9"" tondu r\xE9""cemment."), Common::String("PELOUSE"));
	_r01LookShrub.init(30, Common::String("Cet arbuste porte des fruits ou des graines. Difficile de d\xE9""terminer son esp\xEA""ce."), Common::String("ARBUSTE"));
	_r01TakeSeeds.init(35, Common::String("Ok, vous venez de ramasser... $quelques graines."), Common::String("GRAINE"));
	_r01TakeGravel.init(35, Common::String("Ok, vous venez de ramasser... $une poign\xE9""e de gravillons."), Common::String("GRAVILLONS"));
	_r01LookOutbuildings.init(30, Common::String("Les d\xE9pendances ne sont pas accessibles depuis ce c\xF4""t\xE9""-ci de la maison."), Common::String("BARAQUEMENT"));

	// Room 02: hall
	_r02InfoWakeUp.init(50, Common::String("Vous finissez par reprendre connaissance..."), Common::String("HALL"));
	_r02InfoEnterHall.init(50, Common::String("Vous p\xE9n\xE9trez dans un vaste hall $o\xF9 le marbre le dispute aux dorures."), Common::String("ENTREE HALL"));
	_r02InfoMoanings.init(45, Common::String("Il vous semble entendre $des g\xE9missements venant du sol."), Common::String("CAVE"));
	_r02InfoGhost.init(25, Common::String("On dirait bien que quelqu'un appelle. Le son semble provenir du sous-sol."), Common::String("FANTOME"));
	_r02InfoLamentations.init(40, Common::String("Les lamentations s'amplifient quand vous vous \xE9loignez du hall.$Cela devient insupportable, $vos tympans vont \xE9""clater.$$Vous sombrez dans l'inconscience."), Common::String(""));
	_r02UseSwitch.init(35, Common::String("Vous venez d'allumer la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_r02UseSwitch_2.init(35, Common::String("Vous venez d'\xE9teindre la lumi\xE8re."), Common::String("INTERRUPTEUR"));
	_r02LookSwitch.init(50, Common::String("Il doit commander l'\xE9""clairage de la pi\xE8""ce"), Common::String("INTERRUPTEUR"));
	_r02LookArmchair.init(25, Common::String("Il s'agit d'un v\xE9ritable fauteuil Louis XVI"), Common::String("FAUTEUIL"));
	_r02TakeArmchair.init(25, Common::String("Vous ne pourrez pas l'emmener bien loin et de plus, il a une r\xE9""elle valeur. Fa\xEEtes y donc attention."), Common::String("FAUTEUIL"));
	_r02UseOnScaffold.init(40, Common::String("Voil\xE0 un meilleur emplacement $pour ce fauteuil."), Common::String("ECHAFFAUDAGE"));
	_r02LookStairs.init(50, Common::String("L'escalier-double m\xE8ne \xE0 l'\xE9tage sup\xE9rieur $o\xF9 se trouvent bureau et chambres."), Common::String("ESCALIER"));
	_r02ExitStairs.init(30, Common::String("Indiquez la pi\xE8""ce o\xF9 $vous d\xE9sirez vous rendre."), Common::String("ESCALIER"));
	_r02LookKitchen.init(25, Common::String("Cette porte donne acc\xE8s aux cuisines."), Common::String("CUISINE"));
	_r02ExitKitchen.init(0, Common::String(""), Common::String("CUISINE"));
	_r02ExitOutside.init(0, Common::String(""), Common::String("SORTIE"));
	_r02ExitDiningRoom.init(0, Common::String(""), Common::String("SALLE A MANGER"));
	_r02LookPainting.init(25, Common::String("Il s'agit d'un tableau repr\xE9sentant un jeune \xE9ph\xE8""be dans une posture tr\xE8s onirique."), Common::String("PEINTURE"));
	_r02LookPainting_2.init(45, Common::String("L'esquisse permet d'appr\xE9""cier $le corps parfait d'un jeune mod\xE8le."), Common::String("PEINTURE"));
	_r02LookPainting_3.init(25, Common::String("En d\xE9pit de l'\xE9""clairage insuffisant, il s'agit de toute \xE9vidence d'un croquis \xE9rotique."), Common::String("PEINTURE"));
	_r02LookMessage.init(45, Common::String("Il semble qu'un morceau de papier $soit coinc\xE9 entre le cadre et la toile."), Common::String("MESSAGE"));
	_r02TakeMessage.init(25, Common::String("Il est un peu haut pour que vous puissiez l'atteindre."), Common::String("MESSAGE"));
	_r02TakeMessage_2.init(30, Common::String("Vous escaladez pr\xE9""cautionneusement le fauteuil et r\xE9ussissez \xE0 attraper le message."), Common::String("MESSAGE"));
	_r02LookMaevaPortrait.init(25, Common::String("La tenue l\xE9g\xE8re du mod\xE8le d\xE9note avec son port aristocratique."), Common::String("TABLEAU DE MAEVA"));
	_r02LookBasin.init(30, Common::String("La vasque contient une cl\xE9."), Common::String("VASQUE"));
	_r02TakeBasin.init(37, Common::String("Vous laissez la vasque mais r\xE9""cup\xE9rez la cl\xE9 qu'elle contenait."), Common::String("VASQUE"));
	_r02TakeMaevaPortrait.init(50, Common::String("A moins d'en avoir une utilisation pr\xE9""cise, $pourquoi modifier l'agencement de ce hall?"), Common::String("TABLEAU DE MAEVA"));
	_r02TakePainting.init(25, Common::String("Ce tableau est trop bien fix\xE9 au mur."), Common::String("PEINTURE"));
	_r02LookLibraryDoor.init(40, Common::String("La porte de la biblioth\xE8que $est ferm\xE9""e \xE0 clef."), Common::String("PORTE BIBLIOTHEQUE"));
	_r02ExitLibraryDoor.init(0, Common::String(""), Common::String("PORTE BIBLIOTHEQUE"));
	_r02UseOnLibraryDoor.init(25, Common::String("La serrure est ouverte."), Common::String("PORTE BIBLIOTHEQUE"));
	_r02UseOnDoor.init(25, Common::String("La cl\xE9 ne convient pas \xE0 cette serrure."), Common::String("PORTE"));
	_r02LookMaevaRoomDoor.init(25, Common::String("La chambre de Ma\xEBva se trouve derri\xE8re."), Common::String("PORTE CHAMBRE DE MAEVA"));
	_r02ExitMaevaRoomDoor.init(0, Common::String(""), Common::String("PORTE CHAMBRE DE MAEVA"));
	_r02LookBedroomDoor.init(40, Common::String("Les chambres d'amis sont \xE0 l'\xE9tage."), Common::String("PORTE CHAMBRE"));
	_r02ExitBedroomDoor.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_r02ExitBedroomDoor_2.init(0, Common::String(""), Common::String("PORTE CHAMBRE"));
	_r02LookBathroomDoor.init(35, Common::String("Malheureusement, cette porte semble ferm\xE9""e \xE0 clef."), Common::String("PORTE SALLE DE BAINS"));
	_r02LookBathroomDoor_2.init(25, Common::String("La porte est ouverte."), Common::String("PORTE SALLE DE BAINS"));
	_r02ExitBathroomDoor.init(0, Common::String(""), Common::String("PORTE SALLE DE BAINS"));
	_r02UseOnBathroomDoor.init(35, Common::String("Comme dans les films de James Bond, vous crochetez la serrure.$A votre grande satisfaction, votre tentative est couronn\xE9""e de succ\xE8s."), Common::String("PORTE SALLE DE BAINS"));
	_r02LookChandelier.init(25, Common::String("Il s'agit d'une pi\xE8""ce de grande valeur qui doit faire son poids."), Common::String("LUSTRE"));
	_r02LookChandelier_2.init(25, Common::String("D\xE9""cidement, ce lustre vous \xE9merveille."), Common::String("LUSTRE"));
	_r02LookChandelier_3.init(35, Common::String("Mais votre satisfaction contemplative se transforme en terreur quand ses fixations c\xE8""dent et qu'il s'\xE9""crase sur vous. $Dans un fracas de verre bris\xE9 vous comprenez que la mal\xE9""diction de Castl'X \xE0 encore frapp\xE9."), Common::String("LUSTRE"));
	_r02TakeChandelier.init(25, Common::String("Allons, il est bien mieux o\xF9 il est."), Common::String("LUSTRE"));
	_r02LookWall.init(30, Common::String("Vous notez qu'un pan de mur peut pivoter."), Common::String("PAROI"));
	_r02UseWall.init(30, Common::String("Voil\xE0 une cache habilement camoufl\xE9""e. Elle est ind\xE9tectable si on ne connait pas son existence."), Common::String("PAROI"));
	_r02LookUrn.init(38, Common::String("Elle contient les cendres de Ma\xEBva. $Cela confirme vos pires craintes; $elle a quitt\xE9 notre monde. $Mais peut-\xEAtre qu'en levant $la mal\xE9""diction, pourra-t'elle $revenir parmi les vivants!"), Common::String("URNE"));
	_r02LookRecess.init(45, Common::String("Elle contient une urne fun\xE9raire."), Common::String("CACHE"));
	_r02UseOnUrn.init(41, Common::String("La potion n\xE9""cessite un ingr\xE9""dient qu'il vous manque. R\xE9""f\xE9rez-vous au livre de recettes ou au message en trois parties."), Common::String("URNE"));
	_r02UseOnUrn_2.init(0, Common::String(""), Common::String("URNE"));
	_r02InfoPotion.init(40, Common::String("Vous avez suivi la recette et rajout\xE9 un verre de liqueur du plaisir. $Vous avalez la mixture d'un trait. $Aussit\xF4t, vos sens de la perception $s'en trouvent alt\xE9r\xE9s."), Common::String("URNE"));
	_r02UseOnUrn_3.init(0, Common::String(""), Common::String("URNE"));
	_r02InfoNoExit.init(40, Common::String("L'incantation ne peut se faire $qu'en pr\xE9sence de l'urne."), Common::String(" "));
	_r02InfoSpiritJourney.init(40, Common::String("Votre esprit traverse les plans $et contacte celui de la malheureuse."), Common::String(" "));
	_r02InfoMaevaHorrified.init(40, Common::String("Mais vous voyez l'expression horrifi\xE9""e de Ma\xEBva qui semble fixer un lieu derri\xE8re vous. Vous fa\xEEtes demi-tour et votre sang se glace: votre corps est en train de dispara\xEEtre. Dans votre pr\xE9""cipitation vous n'avez pas du respecter toutes les conditions de l'incantation. Il doit vous manquer un objet familier appartenant \xE0 Ma\xEBva. Il est trop tard, vous voici \xE0 votre tour banni dans les limbes pour l'\xE9ternit\xE9. Vous avez bien rejoint Ma\xEBva mais s\xFBrement pas de la fa\xE7on dont vous l'escomptiez. Castl'X vient de faire une deuxi\xE8me victime."), Common::String(" "));
	_r02InfoDissociation.init(31, Common::String("Vous vous dissociez; vous voyez votre corps aller chercher l'urne et vous la rapporter! Est-ce bien-vous? Vous tenez en m\xEAme temps l'objet ayant appartenu \xE0 la d\xE9""funte. Vous \xEAtes \xE0 deux endroits simultan\xE9ment: $\xE0 Castl'X et dans l'Ether. L'effet de la potion se dissipe et bient\xF4t vous retrouverez votre \xE9tat normal. Vous criez pour enjoindre Ma\xEBva de vous accompagner.             Aucune r\xE9ponse. $  Des vertiges vous prennent. $           'MAEVA!'"), Common::String(" "));
	_r02InfoAwakening.init(40, Common::String("Vous \xE9mergez de l'inconscience.$ Un visage se penche sur vous."), Common::String(" "));
	_r02InfoCongratulations.init(30, Common::String("Bravo, tu as r\xE9ussi \xE0 vaincre la mal\xE9""diction de Castl'X.        Nous voici r\xE9unis ..."), Common::String(" "));
	_r02InfoCopyright.init(30, Common::String("$      (c) MEDIAGOGO 1996      "), Common::String(" "));

	// Room 03: kitchen
	_r03InfoSmell.init(50, Common::String("La cuisine semble d'une propret\xE9 parfaite. $Une l\xE9g\xE8re odeur de gaz vous chatouille le nez."), Common::String("CUISINE"));
	_r03LookHatch.init(30, Common::String("A tout coup, cette trappe permet d'acc\xE9""der \xE0 la cave."), Common::String("TRAPPE"));
	_r03ExitHatch.init(40, Common::String("Essayez plut\xF4t de la soulever."), Common::String("TRAPPE"));
	_r03UseHatch.init(35, Common::String("Effectivement un escalier tr\xE8s raide s'enfonce dans le sol."), Common::String("TRAPPE"));
	_r03LookSink.init(40, Common::String("Parfaitement propre et en \xE9tat."), Common::String("EVIER"));
	_r03LookStove.init(30, Common::String("Apr\xE8s manipulation des boutons, il semble qu'elle soit utilisable."), Common::String("GAZINIERE"));
	_r03UseOnStove.init(30, Common::String("Au moment o\xF9 vous grattez l'allumette vous r\xE9""alisez votre erreur: l'air \xE9tait impr\xE9gn\xE9 de gaz. Dommage ... l'explosion suit de quelques instants vos derni\xE8res pens\xE9""es."), Common::String("GAZINIERE"));
	_r03UseOnStove_2.init(30, Common::String("Vous v\xE9rifiez le bon fonctionnement de l'appareil et vous vous f\xE9licitez r\xE9troactivement d'avoir ouvert la fen\xEAtre. Gaz et \xE9tincelle n'ont jamais fait bon m\xE9nage."), Common::String("GAZINIERE"));
	_r03LookWindow.init(30, Common::String("Elle est \xE0 double vitrage; cela vaut mieux car la saison commence \xE0 fraichir."), Common::String("FENETRE"));
	_r03UseWindow.init(30, Common::String("Ce n'est point une mauvaise id\xE9""e \xE9tant donn\xE9 la concentration \xE9lev\xE9""e de gaz."), Common::String("FENETRE"));
	_r03LookHood.init(30, Common::String("Elle peut fonctionner en mode aspiration ou soufflerie."), Common::String("HOTTE"));
	_r03UseHood.init(30, Common::String("$L'appareil se met en marche.$"), Common::String("HOTTE"));
	_r03InfoBut.init(30, Common::String("$Mais, ...$"), Common::String(" "));
	_r03InfoObjectOnGrid.init(30, Common::String("$...mais il semble qu'un objet soit tomb\xE9 sur la grille de protection.$"), Common::String(" "));
	_r03LookObject.init(25, Common::String("Il s'agit d'un papier gras sur lequel on distingue des signes."), Common::String("OBJET"));
	_r03TakeObject.init(35, Common::String("Les mailles de la grille $sont trop fines."), Common::String("OBJET"));
	_r03LookGrid.init(50, Common::String("Elle est fix\xE9""e par quelques vis. $Il ne devrait pas \xEAtre trop dur de la d\xE9monter."), Common::String("GRILLE"));
	_r03LookPlant.init(40, Common::String("Voil\xE0 une esp\xE8""ce exotique qui aurait $bien besoin d'\xEAtre arros\xE9""e."), Common::String("PLANTE"));
	_r03LookPot.init(30, Common::String("Rien de sp\xE9""cial n'est dissimul\xE9 \xE0 l'int\xE9rieur."), Common::String("MARMITE"));
	_r03TakePot.init(40, Common::String("Vous venez de prendre une marmite."), Common::String("MARMITE"));
	_r03LookPans.init(40, Common::String("Il s'agit d'ustensiles en cuivre."), Common::String("CASSEROLES"));
	_r03LookDrawer.init(30, Common::String("Il ne contient que des couverts sans int\xE9r\xEAt particulier."), Common::String("TIROIR"));
	_r03LookDrawer_2.init(30, Common::String("S'y trouvent un tire-bouchon et un livret de cuisine."), Common::String("TIROIR"));
	_r03UseDrawer.init(0, Common::String(""), Common::String("TIROIR"));
	_r03LookBook.init(25, Common::String("Il s'agit d'un recueil culinaire de recettes orientales. Certaines pages sont manquantes."), Common::String("LIVRE"));
	_r03TakeBook.init(30, Common::String("Ok, vous venez de prendre un livre de recettes."), Common::String("LIVRE"));
	_r03LookCorkscrew.init(30, Common::String("Il s'agit d'un tire-bouchon."), Common::String("TIRE-BOUCHON"));
	_r03TakeCorkscrew.init(30, Common::String("Ok, vous venez de prendre un tire-bouchon."), Common::String("TIRE-BOUCHON"));
	_r03UseOnGrid.init(30, Common::String("Apr\xE8s avoir retir\xE9 la grille, vous r\xE9""cup\xE9rez l'objet qui s'av\xE8re \xEAtre une page tr\xE8s endommag\xE9""e d'un livre de recettes."), Common::String(""));
	_r03UseOnPans.init(30, Common::String("Vous avez r\xE9uni tous les ingr\xE9""dients sauf le Gingembre."), Common::String("CASSEROLES"));
	_r03UseOnPans_2.init(30, Common::String("Et voil\xE0 pour mettre la derni\xE8re touche \xE0 cette excellente recette."), Common::String("CASSEROLES"));
	_r03LookPans_2.init(30, Common::String("Cette casserole contient d\xE9sormais une excellente recette aphrodisiaque."), Common::String("CASSEROLES"));
	_r03ExitCellar.init(0, Common::String(""), Common::String("CAVE"));
	_r03ExitHall.init(0, Common::String(""), Common::String("HALL"));
	_r03InfoTrashBinEmpty.init(30, Common::String("La poubelle est vide."), Common::String("POUBELLE"));
	_r03UseOnTrashBin.init(50, Common::String("Vous venez de d\xE9posez cet objet dans la poubelle."), Common::String("POUBELLE"));
	_r03UseOnTrashBin_2.init(50, Common::String("La poubelle est pleine."), Common::String("POUBELLE"));
	_r03LookTrashBin.init(0, Common::String(""), Common::String("POUBELLE"));
}

} // End of namespace Castlx
