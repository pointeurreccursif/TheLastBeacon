# The Last Beacon — contenu du board Miro (extrait le 2026-12-11)

## Résumé (RGD)
Jeu à un seul bouton où le joueur, dernier gardien d'un phare, guide des bateaux à travers des récifs pendant la nuit. Il n'a qu'une lumière pour plusieurs bateaux en danger : chaque seconde passée à en éclairer un laisse les autres dériver dans le noir.

Vue du dessus. Le phare est au centre de l'écran et son faisceau tourne automatiquement, à vitesse constante. Le joueur ne contrôle ni les navires ni la direction du phare.
- Maintenir le bouton : agit sur le faisceau et consomme de l'énergie (huile).
- Relâcher : la rotation reprend et l'énergie se régénère progressivement.
- Ne rien faire : les navires et les créatures continuent de se déplacer.
Le défi repose sur le moment choisi pour agir.

## 3C
- Caméra : vue du dessus, fixe, phare au centre. Toute la baie est à l'écran ; seule la nuit cache les récifs et les bateaux hors du faisceau.
- Contrôle : bouton relâché = le faisceau tourne seul à vitesse constante. Bouton maintenu = le faisceau se fige et consomme de l'huile.
- Personnage : le phare, fixe au centre de la baie. Le joueur agit uniquement par son faisceau.

## Compétition du concept
- Lighthouse Keeper : contrôle manuel du faisceau à la souris → on le remplace par une rotation automatique (anticipation, timing). Gestion énergétique → combinée à la rotation, le joueur doit anticiper. Menaces : récifs, pirates, tempêtes. Ambiance : stratégique/occasionnel → on adopte une horreur lovecraftienne (isolement, vulnérabilité, responsabilité ; tension et soulagement).
- Five Nights at Freddy's : énergie limitée → régénération quand la lumière est éteinte (alternance intervention/attente). Surveillance par caméras → menaces regroupées dans une vue du dessus (anticipation des trajectoires, priorisation). Progression par nuit → nouveaux types de menaces et conditions sans nouvelles commandes. Sentiment d'impuissance → rotation automatique imposée : attendre le bon moment.

## Boucle OCR
Objectif : sauver les navires (les guider au port) → Challenge : figer le faisceau au bon moment avec une huile limitée (vent, récifs, créatures) → Récompense : +25 d’huile par navire sauvé, et une amélioration du phare à l’aube → (recommence)

## Progression
5 nuits ; chaque nuit ajoute une seule nouvelle contrainte.
Défi : répartir une ressource rare (la lumière) entre plusieurs besoins simultanés — lire la situation, décider qui éclairer et combien de temps, exécuter au bon moment.
Difficulté sur 3 axes : nombre de bateaux, visibilité (brouillard, récifs cachés, monstres marins), vitesse (rotation, vent, dérive).
Flow d'une nuit : Crépuscule (repérer les récifs) → Nuit (bateaux à intervalles, faisceau tourne) → Gestion (alterner rotation/figé ; bateaux sauvés = huile ; naufrages = réputation) → Pic de tension (dernier tiers) → Aube (réputation → 1 à 3 étoiles) → Entre deux nuits (améliorations : lentille plus large, réservoir plus grand, rotation plus rapide).

## Mécaniques (Behaviour)
Activation / désactivation du faisceau ; consommation énergétique ; régénération énergétique ; épuisement (extinction à 0) ; réactivation après un seuil minimal ; rotation automatique 360° ; interaction avec les obstacles (éclairés = détectables) ; interaction avec les navires (ajustent leur trajectoire si un obstacle éclairé est sur leur chemin) ; interaction avec les créatures (repoussées après exposition suffisante) ; accès (activable à tout moment si énergie suffisante).

## Mécanique choisie : Faisceau figé
Maintenir le bouton = le faisceau arrête de tourner et reste pointé. Tout bateau dans le cône avance en ligne droite vers le port, sans dériver. L'huile diminue tant que le bouton est maintenu ; au relâchement la rotation reprend là où elle s'était arrêtée.
Intention design : créer un dilemme d'attention. Chaque seconde de maintien est un choix ; le joueur ne peut pas tout sauver → prioriser, accepter des sacrifices → responsabilité sous pression.
Règles : entrée (maintenu = figé / relâché = rotation) ; effet (dans le cône = pas de dérive, cap au port ; hors cône = dérive au vent) ; coût (huile à rythme constant, rotation gratuite) ; huile à zéro (ne fige plus) ; gain (chaque bateau qui accoste rend une quantité fixe d'huile).

## Content
Animation 2D / VFX : activation, désactivation, changement de trajectoire, créature repoussée, rotation du faisceau, extinction forcée, clignotement faible énergie, illumination des obstacles.
UI/HUD : indicateur d'orientation du faisceau éteint, jauge énergétique, feedback navire perdu / sauvé, indication de la commande unique, avertissement d'énergie faible, indicateur de recharge.
Audio : activation/désactivation du phare, cri de la créature repoussée, avertissement d'énergie faible, corne de brume du navire sauvé.

## Consignes du prof (TP3 — 8DJV105)
Jeu 1 bouton ; RGD, compétition, 3C ; boucle OCR (graphique + éléments + systèmes) ; progression (défi + flow) ; liste des mécaniques + intention + une mécanique définie. Remise lien Miro le 16 décembre (Moodle, NOMDEFAMILLEPrénom_NOMDEFAMILLEPrénom-TP3-TitreDeJeu).
Pondération /50 : Résumé de l'expérience 7 · Boucle OCR 5 · Progression 10 · Mécanique 15 · Consignes 3 · Présentation 10.
