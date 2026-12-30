<div align="center">

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="docs/banner.png">
  <img src="docs/banner.gif" alt="Sesame. Sur une page d'inscription, l'agent tape l'adresse. La fenêtre de Sesame demande s'il faut créer ce compte avec un nouveau mot de passe. Un clic sur Oui, et les deux champs se remplissent de graines de sésame." width="100%">
</picture>

### Ton agent IA ouvre le compte. Tu cliques sur Oui.<br>Le mot de passe ne lui est jamais donné.

[![Télécharger pour Windows](https://img.shields.io/badge/T%C3%A9l%C3%A9charger_pour_Windows-9678FF?style=for-the-badge)](https://github.com/peredchicago/Sesame/releases/latest/download/sesame.exe)

Windows 11 · écrit en [Blood](https://github.com/anomalyco/blood) · [MIT](LICENSE) · [English](README.md)

</div>

Un agent sait remplir un formulaire d'inscription, mais ce n'est pas à lui de choisir, voir ou taper tes mots de passe. Sesame est un petit programme Windows qui fait cette seule étape : il fabrique le mot de passe, le garde et le met dans la page après un vrai clic de ta part.

## Installer

1. [Télécharge `sesame.exe`](https://github.com/peredchicago/Sesame/releases/latest/download/sesame.exe) et mets-le dans un dossier où il restera. Rien d'autre à installer.
2. Double-clique dessus et choisis Oui : il copie la consigne pour ton agent, avec le bon chemin dedans.
3. Colle-la à ton agent. Il doit pouvoir lancer un programme sur ton PC et remplir une page dans ton navigateur.

Le fichier n'est pas signé, donc Windows peut t'avertir la première fois : **Informations complémentaires**, puis **Exécuter quand même**. Son SHA-256 est sur la [page de la version](https://github.com/peredchicago/Sesame/releases/latest). Il ne se met pas à jour tout seul. Pour l'enlever, supprime le fichier, puis les mots de passe aux [deux endroits](#où-sont-les-mots-de-passe) où ils sont gardés.

## Fonctionnement

1. L'agent remplit la page (nom, adresse) et lance `sesame --creer example.com toi@example.com "Titre de l'onglet"`.
2. Une petite fenêtre te demande. Tu cliques sur **Oui, crée le compte**.
3. Sesame affiche l'onglet, fabrique un mot de passe de 20 signes, le garde, puis remplit le champ et sa confirmation.
4. L'agent lit `rempli (champs : 2)`, jamais le mot de passe, et envoie le formulaire.

| Commande | Effet |
|---|---|
| `sesame --creer <site> <compte> [titre de l'onglet]` | Nouveau mot de passe, ou celui déjà gardé pour ce compte |
| `sesame --connecter <site> <compte> [titre de l'onglet]` | Remet le mot de passe gardé |
| `sesame --liste` | Sites et comptes, jamais les mots de passe |

Codes : `0` rempli, `1` panne, `2` mauvaise commande, `3` pas de réponse en 10 minutes, `4` fenêtre fermée, `5` rien de gardé.

La fenêtre du navigateur ne doit pas être réduite, et un seul onglet doit porter ce titre.

## Ses règles

- **Un vrai clic.** Seul un vrai clic sur Oui, ou une vraie touche F8, donne l'accord. Les clics et touches simulés par un programme sont ignorés. C'est voulu, ne pas l'enlever.
- **Le bon site seulement**, en `https`, ou un de ses sous-domaines.
- **Un champ de mot de passe seulement**, jamais un champ de texte visible.
- **Gardé avant d'être écrit**, et jamais remplacé.
- **Aucun code réseau.**

Si la page a trop de champs, Sesame le dit : clique dans le bon, puis F8. F8 marche à tout moment tant que la fenêtre est ouverte, dans tout champ de mot de passe du bon site. Pour capter cette touche, Sesame écoute le clavier tant que sa fenêtre est ouverte : toutes les frappes passent par lui, il ne réagit qu'à F8 et n'en garde aucune.

## Où sont les mots de passe

- Dans le Gestionnaire d'identification de Windows, lignes `Sesame/…`.
- Dans `%USERPROFILE%\Sesame\mots-de-passe.txt`, pour que tu puisses les lire. **Ce fichier n'est pas chiffré.** Chaque remplissage, connexion comprise, y réécrit le mot de passe : effacer ou modifier une ligne à la main ne tient pas.

## Ce dont il ne protège pas

Sesame garde les mots de passe hors de la conversation de l'agent. Ce n'est pas une prison.

- Tout programme lancé sous ta session Windows peut lire ce fichier et ces identifiants, un agent qui a accès à tes fichiers aussi.
- Une fois le champ rempli, celui qui pilote le navigateur peut le lire dans la page.
- Les captchas et les codes SMS restent à toi.
- Un site qui refuse 20 signes, ou l'un de `!?#@-_`, refusera le mot de passe.
- Le projet est jeune, écrit dans un langage en pré-alpha, et personne ne l'a audité.

Compilation et essais : voir [README.md](README.md#build).
