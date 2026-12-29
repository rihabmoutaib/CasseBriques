#include <SDL2/SDL.h>
#include <stdio.h>

/* Dimensions de la fenetre et parametres de la grille */
#define LARGEUR 800
#define HAUTEUR 600
#define LIGNES_BRIQUES 5
#define COLONNES_BRIQUES 10

/* Parametres de vitesse de la balle */
#define VITESSE_INITIALE_X 4.0f
#define VITESSE_INITIALE_Y 4.5f
#define ACCELERATION_PAR_IMPACT 0.14f
#define VITESSE_MAX_Y 9.5f

/* Etats principaux du jeu */
#define ETAT_ACCUEIL 0
#define ETAT_JEU 1
#define ETAT_PAUSE 2
#define ETAT_VICTOIRE 3
#define ETAT_GAME_OVER 4

/* Verifie si le curseur (mx, my) se trouve dans un rectangle */
int point_dans_rect(int mx, int my, SDL_Rect r) {
    return (mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h);
}

/* Dessine un fond avec un degrade vertical harmonieux */
void dessiner_fond_degrade(SDL_Renderer *renderer, SDL_Color haut, SDL_Color bas) {
    int y;
    for (y = 0; y < HAUTEUR; y++) {
        float t = (float)y / (float)HAUTEUR;
        Uint8 r = (Uint8)(haut.r + t * (bas.r - haut.r));
        Uint8 g = (Uint8)(haut.g + t * (bas.g - haut.g));
        Uint8 b = (Uint8)(haut.b + t * (bas.b - haut.b));
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderDrawLine(renderer, 0, y, LARGEUR, y);
    }
}

/* Dessine un cercle plein */
void dessiner_cercle_plein(SDL_Renderer *renderer, int cx, int cy, int rayon) {
    int dx, dy;
    for (dy = -rayon; dy <= rayon; dy++) {
        for (dx = -rayon; dx <= rayon; dx++) {
            if (dx * dx + dy * dy <= rayon * rayon) {
                SDL_RenderDrawPoint(renderer, cx + dx, cy + dy);
            }
        }
    }
}

/* Dessine la balle ronde avec effet de relief et reflet lumineux */
void dessiner_balle_esthetique(SDL_Renderer *renderer, int cx, int cy, int rayon) {
    /* Halo exterieur doux */
    SDL_SetRenderDrawColor(renderer, 255, 130, 30, 255);
    dessiner_cercle_plein(renderer, cx, cy, rayon);

    /* Corps principal dore */
    SDL_SetRenderDrawColor(renderer, 255, 185, 55, 255);
    dessiner_cercle_plein(renderer, cx - 1, cy - 1, rayon - 2);

    /* Reflet speculaire blanc */
    SDL_SetRenderDrawColor(renderer, 255, 250, 235, 255);
    dessiner_cercle_plein(renderer, cx - rayon / 3, cy - rayon / 3, (rayon >= 6) ? 2 : 1);
}

/* Retourne la matrice 5x7 d'un caractere majuscule, chiffre ou symbole */
void obtenir_motif_caractere(char c, unsigned char motif[7]) {
    int i;
    for (i = 0; i < 7; i++) {
        motif[i] = 0;
    }

    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }

    switch (c) {
        case 'A': { unsigned char m[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'B': { unsigned char m[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'C': { unsigned char m[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'D': { unsigned char m[7] = {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'E': { unsigned char m[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'F': { unsigned char m[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'G': { unsigned char m[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'H': { unsigned char m[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'I': { unsigned char m[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'J': { unsigned char m[7] = {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'K': { unsigned char m[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'L': { unsigned char m[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'M': { unsigned char m[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'N': { unsigned char m[7] = {0x11,0x19,0x15,0x13,0x11,0x11,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'O': { unsigned char m[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'P': { unsigned char m[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'Q': { unsigned char m[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'R': { unsigned char m[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'S': { unsigned char m[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'T': { unsigned char m[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'U': { unsigned char m[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'V': { unsigned char m[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'W': { unsigned char m[7] = {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'X': { unsigned char m[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'Y': { unsigned char m[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case 'Z': { unsigned char m[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '0': { unsigned char m[7] = {0x0E,0x13,0x15,0x19,0x11,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '1': { unsigned char m[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '2': { unsigned char m[7] = {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '3': { unsigned char m[7] = {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '4': { unsigned char m[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '5': { unsigned char m[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '6': { unsigned char m[7] = {0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '7': { unsigned char m[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '8': { unsigned char m[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '9': { unsigned char m[7] = {0x0E,0x11,0x11,0x0F,0x01,0x01,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case ':': { unsigned char m[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '-': { unsigned char m[7] = {0x00,0x00,0x00,0x0E,0x00,0x00,0x00}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '.': { unsigned char m[7] = {0x00,0x00,0x00,0x00,0x00,0x06,0x06}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '!': { unsigned char m[7] = {0x04,0x04,0x04,0x04,0x04,0x00,0x04}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '/': { unsigned char m[7] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case '[': { unsigned char m[7] = {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        case ']': { unsigned char m[7] = {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
        default:  { unsigned char m[7] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00}; for(i=0;i<7;i++) motif[i]=m[i]; break; }
    }
}

/* Dessine une chaine de caracteres */
void dessiner_texte(SDL_Renderer *renderer, const char *texte, int x, int y, int taille_pixel, SDL_Color couleur) {
    int index = 0;
    int ligne, col;
    unsigned char motif[7];

    SDL_SetRenderDrawColor(renderer, couleur.r, couleur.g, couleur.b, couleur.a);

    while (texte[index] != '\0') {
        obtenir_motif_caractere(texte[index], motif);
        for (ligne = 0; ligne < 7; ligne++) {
            for (col = 0; col < 5; col++) {
                if (motif[ligne] & (1 << (4 - col))) {
                    SDL_Rect bloc = {
                        x + index * (6 * taille_pixel) + col * taille_pixel,
                        y + ligne * taille_pixel,
                        taille_pixel,
                        taille_pixel
                    };
                    SDL_RenderFillRect(renderer, &bloc);
                }
            }
        }
        index++;
    }
}

/* Dessine un texte avec ombre portee pour un rendu plus moderne */
void dessiner_texte_ombre(SDL_Renderer *renderer, const char *texte, int x, int y, int taille_pixel, SDL_Color couleur) {
    SDL_Color ombre = { 10, 14, 28, 255 };
    dessiner_texte(renderer, texte, x + 3, y + 3, taille_pixel, ombre);
    dessiner_texte(renderer, texte, x, y, taille_pixel, couleur);
}

/* Calcule la largeur totale d'une chaine en pixels */
int largeur_texte(const char *texte, int taille_pixel) {
    int longueur = 0;
    while (texte[longueur] != '\0') {
        longueur++;
    }
    if (longueur == 0) return 0;
    return longueur * (6 * taille_pixel) - taille_pixel;
}

/* Dessine un bouton moderne avec ombre, effet de survol et reflet superieur */
void dessiner_bouton_esthetique(
    SDL_Renderer *renderer,
    SDL_Rect rect,
    SDL_Color fond_normal,
    SDL_Color fond_survol,
    SDL_Color bordure,
    const char *libelle,
    int taille_pixel,
    SDL_Color couleur_texte,
    int survole
) {
    SDL_Color fond = survole ? fond_survol : fond_normal;

    /* Ombre portee sous le bouton */
    SDL_Rect ombre = { rect.x + 4, rect.y + 5, rect.w, rect.h };
    SDL_SetRenderDrawColor(renderer, 10, 13, 25, 255);
    SDL_RenderFillRect(renderer, &ombre);

    /* Corps du bouton */
    SDL_SetRenderDrawColor(renderer, fond.r, fond.g, fond.b, fond.a);
    SDL_RenderFillRect(renderer, &rect);

    /* Bande lumineuse en haut du bouton */
    SDL_Rect reflet = { rect.x + 2, rect.y + 2, rect.w - 4, 4 };
    Uint8 rr = (fond.r + 35 > 255) ? 255 : (Uint8)(fond.r + 35);
    Uint8 rg = (fond.g + 35 > 255) ? 255 : (Uint8)(fond.g + 35);
    Uint8 rb = (fond.b + 35 > 255) ? 255 : (Uint8)(fond.b + 35);
    SDL_SetRenderDrawColor(renderer, rr, rg, rb, 255);
    SDL_RenderFillRect(renderer, &reflet);

    /* Bordure */
    SDL_SetRenderDrawColor(renderer, bordure.r, bordure.g, bordure.b, bordure.a);
    SDL_RenderDrawRect(renderer, &rect);

    /* Texte centre */
    int tx = rect.x + (rect.w - largeur_texte(libelle, taille_pixel)) / 2;
    int ty = rect.y + (rect.h - 7 * taille_pixel) / 2;
    dessiner_texte(renderer, libelle, tx, ty, taille_pixel, couleur_texte);
}

/* Dessine une brique avec relief 3D et indicateurs visuels de resistance */
void dessiner_brique_esthetique(SDL_Renderer *renderer, SDL_Rect rect, int pv) {
    SDL_Color base, clair, sombre;
    int k;

    if (pv >= 3) {
        base   = (SDL_Color){ 155, 65, 210, 255 };
        clair  = (SDL_Color){ 205, 120, 245, 255 };
        sombre = (SDL_Color){ 95, 30, 140, 255 };
    } else if (pv == 2) {
        base   = (SDL_Color){ 235, 135, 45, 255 };
        clair  = (SDL_Color){ 255, 185, 95, 255 };
        sombre = (SDL_Color){ 165, 80, 15, 255 };
    } else {
        base   = (SDL_Color){ 55, 175, 235, 255 };
        clair  = (SDL_Color){ 125, 215, 255, 255 };
        sombre = (SDL_Color){ 25, 110, 165, 255 };
    }

    /* Corps principal */
    SDL_SetRenderDrawColor(renderer, base.r, base.g, base.b, 255);
    SDL_RenderFillRect(renderer, &rect);

    /* Reflet haut et gauche */
    SDL_SetRenderDrawColor(renderer, clair.r, clair.g, clair.b, 255);
    SDL_RenderDrawLine(renderer, rect.x + 1, rect.y + 1, rect.x + rect.w - 2, rect.y + 1);
    SDL_RenderDrawLine(renderer, rect.x + 1, rect.y + 2, rect.x + rect.w - 3, rect.y + 2);
    SDL_RenderDrawLine(renderer, rect.x + 1, rect.y + 1, rect.x + 1, rect.y + rect.h - 2);

    /* Ombre bas et droite */
    SDL_SetRenderDrawColor(renderer, sombre.r, sombre.g, sombre.b, 255);
    SDL_RenderDrawLine(renderer, rect.x + 1, rect.y + rect.h - 2, rect.x + rect.w - 2, rect.y + rect.h - 2);
    SDL_RenderDrawLine(renderer, rect.x + rect.w - 2, rect.y + 1, rect.x + rect.w - 2, rect.y + rect.h - 2);

    /* Contour fin */
    SDL_SetRenderDrawColor(renderer, 235, 242, 255, 255);
    SDL_RenderDrawRect(renderer, &rect);

    /* Petits points indicateurs de coups restants au centre */
    int largeur_pips = pv * 6 + (pv - 1) * 4;
    int px = rect.x + (rect.w - largeur_pips) / 2;
    int py = rect.y + (rect.h - 4) / 2;
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (k = 0; k < pv; k++) {
        SDL_Rect pip = { px + k * 10, py, 6, 4 };
        SDL_RenderFillRect(renderer, &pip);
    }
}

/* Dessine la raquette avec finition metallisee et embouts colores */
void dessiner_raquette_esthetique(SDL_Renderer *renderer, SDL_Rect rect) {
    /* Ombre legere */
    SDL_Rect ombre = { rect.x + 2, rect.y + 3, rect.w, rect.h };
    SDL_SetRenderDrawColor(renderer, 10, 14, 26, 255);
    SDL_RenderFillRect(renderer, &ombre);

    /* Corps principal */
    SDL_SetRenderDrawColor(renderer, 225, 235, 250, 255);
    SDL_RenderFillRect(renderer, &rect);

    /* Bande brillante superieure */
    SDL_Rect reflet = { rect.x + 12, rect.y + 2, rect.w - 24, 4 };
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &reflet);

    /* Embouts lateraux cyan */
    SDL_Rect bout_g = { rect.x, rect.y, 12, rect.h };
    SDL_Rect bout_d = { rect.x + rect.w - 12, rect.y, 12, rect.h };
    SDL_SetRenderDrawColor(renderer, 70, 190, 250, 255);
    SDL_RenderFillRect(renderer, &bout_g);
    SDL_RenderFillRect(renderer, &bout_d);

    /* Contour */
    SDL_SetRenderDrawColor(renderer, 140, 210, 255, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

/* Calcule la vitesse verticale selon le nombre total d'impacts sur les briques */
float calculer_vitesse_y(int nb_impacts) {
    float vy = VITESSE_INITIALE_Y + (float)nb_impacts * ACCELERATION_PAR_IMPACT;
    if (vy > VITESSE_MAX_Y) {
        vy = VITESSE_MAX_Y;
    }
    return vy;
}

/* Initialise ou reinitialise completement la partie */
void reinitialiser_partie(
    float *raquette_x, float raquette_w, float raquette_y,
    float *balle_x, float *balle_y, int balle_rayon,
    float *balle_vx, float *balle_vy,
    int *balle_lancee,
    int pv_briques[LIGNES_BRIQUES][COLONNES_BRIQUES],
    int *briques_actives,
    int *nb_impacts,
    int *score,
    int *vies
) {
    int i, j;

    *raquette_x = (LARGEUR - raquette_w) / 2.0f;
    *balle_lancee = 0;
    *balle_x = *raquette_x + raquette_w / 2.0f;
    *balle_y = raquette_y - (float)balle_rayon - 2.0f;

    *score = 0;
    *vies = 3;
    *nb_impacts = 0;
    *briques_actives = 0;

    for (i = 0; i < LIGNES_BRIQUES; i++) {
        for (j = 0; j < COLONNES_BRIQUES; j++) {
            int est_cote = (j <= 1 || j >= COLONNES_BRIQUES - 2);
            if (est_cote || i == 0) {
                pv_briques[i][j] = 3;
            } else if (j == 2 || j == COLONNES_BRIQUES - 3 || i == 1) {
                pv_briques[i][j] = 2;
            } else {
                pv_briques[i][j] = 1;
            }
            (*briques_actives)++;
        }
    }

    *balle_vx = VITESSE_INITIALE_X;
    *balle_vy = -VITESSE_INITIALE_Y;
}

int main(int argc, char *argv[]) {
    /* 1. Initialisation de SDL2 */
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("Erreur SDL_Init : %s\n", SDL_GetError());
        return 1;
    }

    /* 2. Creation de la fenetre principale */
    SDL_Window *window = SDL_CreateWindow(
        "Casse-Briques",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        LARGEUR,
        HAUTEUR,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        printf("Erreur SDL_CreateWindow : %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    /* 3. Creation du moteur de rendu accelere */
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        printf("Erreur SDL_CreateRenderer : %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    /* 4. Variables de jeu */
    float raquette_w = 126.0f;
    float raquette_h = 16.0f;
    float raquette_x = (LARGEUR - raquette_w) / 2.0f;
    float raquette_y = HAUTEUR - 42.0f;
    float raquette_vitesse = 10.5f;

    int balle_rayon = 9;
    float balle_x = 0.0f;
    float balle_y = 0.0f;
    float balle_vx = VITESSE_INITIALE_X;
    float balle_vy = -VITESSE_INITIALE_Y;
    int balle_lancee = 0;

    int brique_w = 70;
    int brique_h = 24;
    int brique_espace = 6;
    int marge_gauche = 23;
    int marge_haut = 66;

    int pv_briques[LIGNES_BRIQUES][COLONNES_BRIQUES];
    int briques_actives = 0;
    int nb_impacts = 0;
    int score = 0;
    int vies = 3;
    int etat_jeu = ETAT_ACCUEIL;

    int souris_x = LARGEUR / 2;
    int souris_y = HAUTEUR / 2;

    char texte_hud[96];
    char titre_fenetre[180];

    /* Boutons interactifs */
    SDL_Rect btn_entree_accueil = { 230, 395, 340, 58 };
    SDL_Rect btn_pause_haut     = { 330, 10, 140, 34 };
    SDL_Rect btn_reprendre      = { 215, 298, 170, 48 };
    SDL_Rect btn_rejouer_pause  = { 415, 298, 170, 48 };
    SDL_Rect btn_rejouer_fin    = { 265, 326, 270, 52 };

    /* Palette harmonisee */
    SDL_Color fond_haut       = { 14, 20, 44, 255 };
    SDL_Color fond_bas        = { 28, 18, 52, 255 };
    SDL_Color blanc           = { 248, 250, 255, 255 };
    SDL_Color gris_clair      = { 185, 205, 235, 255 };
    SDL_Color cyan            = { 95, 215, 255, 255 };
    SDL_Color vert_clair      = { 125, 248, 165, 255 };
    SDL_Color rouge_clair     = { 255, 120, 135, 255 };
    SDL_Color jaune           = { 255, 215, 85, 255 };

    SDL_Color btn_vert        = { 36, 145, 88, 255 };
    SDL_Color btn_vert_hover  = { 48, 175, 108, 255 };
    SDL_Color btn_bleu        = { 36, 74, 142, 255 };
    SDL_Color btn_bleu_hover  = { 52, 98, 180, 255 };
    SDL_Color btn_orange      = { 190, 105, 32, 255 };
    SDL_Color btn_orange_hov  = { 220, 125, 42, 255 };

    reinitialiser_partie(
        &raquette_x, raquette_w, raquette_y,
        &balle_x, &balle_y, balle_rayon,
        &balle_vx, &balle_vy,
        &balle_lancee,
        pv_briques,
        &briques_actives,
        &nb_impacts,
        &score,
        &vies
    );

    SDL_Event event;
    int running = 1;
    int i, j;

    /* 5. Boucle principale */
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
            /* Suivi permanent de la souris (survol des boutons + deplacement raquette) */
            else if (event.type == SDL_MOUSEMOTION) {
                souris_x = event.motion.x;
                souris_y = event.motion.y;
                if (etat_jeu == ETAT_JEU) {
                    raquette_x = (float)souris_x - raquette_w / 2.0f;
                }
            }
            /* Clics souris sur les boutons et lancement de balle */
            else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                int mx = event.button.x;
                int my = event.button.y;

                if (etat_jeu == ETAT_ACCUEIL) {
                    if (point_dans_rect(mx, my, btn_entree_accueil)) {
                        etat_jeu = ETAT_JEU;
                    }
                } else if (etat_jeu == ETAT_JEU) {
                    if (point_dans_rect(mx, my, btn_pause_haut)) {
                        etat_jeu = ETAT_PAUSE;
                    } else if (!balle_lancee) {
                        balle_lancee = 1;
                    }
                } else if (etat_jeu == ETAT_PAUSE) {
                    if (point_dans_rect(mx, my, btn_reprendre)) {
                        etat_jeu = ETAT_JEU;
                    } else if (point_dans_rect(mx, my, btn_rejouer_pause)) {
                        reinitialiser_partie(
                            &raquette_x, raquette_w, raquette_y,
                            &balle_x, &balle_y, balle_rayon,
                            &balle_vx, &balle_vy,
                            &balle_lancee,
                            pv_briques,
                            &briques_actives,
                            &nb_impacts,
                            &score,
                            &vies
                        );
                        etat_jeu = ETAT_JEU;
                    }
                } else if (etat_jeu == ETAT_VICTOIRE || etat_jeu == ETAT_GAME_OVER) {
                    if (point_dans_rect(mx, my, btn_rejouer_fin)) {
                        reinitialiser_partie(
                            &raquette_x, raquette_w, raquette_y,
                            &balle_x, &balle_y, balle_rayon,
                            &balle_vx, &balle_vy,
                            &balle_lancee,
                            pv_briques,
                            &briques_actives,
                            &nb_impacts,
                            &score,
                            &vies
                        );
                        etat_jeu = ETAT_JEU;
                    }
                }
            }
            /* Raccourcis clavier optionnels */
            else if (event.type == SDL_KEYDOWN) {
                SDL_Keycode touche = event.key.keysym.sym;
                if (etat_jeu == ETAT_ACCUEIL && (touche == SDLK_RETURN || touche == SDLK_SPACE)) {
                    etat_jeu = ETAT_JEU;
                } else if (etat_jeu == ETAT_JEU && touche == SDLK_SPACE && !balle_lancee) {
                    balle_lancee = 1;
                }
            }
        }

        /* Physique du jeu */
        if (etat_jeu == ETAT_JEU) {
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) {
                raquette_x -= raquette_vitesse;
            }
            if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) {
                raquette_x += raquette_vitesse;
            }

            if (raquette_x < 0.0f) {
                raquette_x = 0.0f;
            }
            if (raquette_x + raquette_w > LARGEUR) {
                raquette_x = LARGEUR - raquette_w;
            }

            if (!balle_lancee) {
                balle_x = raquette_x + raquette_w / 2.0f;
                balle_y = raquette_y - (float)balle_rayon - 2.0f;
            } else {
                balle_x += balle_vx;
                balle_y += balle_vy;

                if (balle_x - balle_rayon <= 0.0f) {
                    balle_x = (float)balle_rayon;
                    balle_vx = -balle_vx;
                }
                if (balle_x + balle_rayon >= LARGEUR) {
                    balle_x = (float)(LARGEUR - balle_rayon);
                    balle_vx = -balle_vx;
                }

                if (balle_y - balle_rayon <= 54.0f) {
                    balle_y = 54.0f + (float)balle_rayon;
                    balle_vy = -balle_vy;
                }

                /* Perte d'une vie */
                if (balle_y - balle_rayon > HAUTEUR) {
                    vies--;
                    if (vies <= 0) {
                        vies = 0;
                        etat_jeu = ETAT_GAME_OVER;
                    } else {
                        float vy_actuelle = calculer_vitesse_y(nb_impacts);
                        float vx_actuelle = VITESSE_INITIALE_X + (vy_actuelle - VITESSE_INITIALE_Y) * 0.85f;
                        balle_lancee = 0;
                        balle_x = raquette_x + raquette_w / 2.0f;
                        balle_y = raquette_y - (float)balle_rayon - 2.0f;
                        balle_vx = vx_actuelle;
                        balle_vy = -vy_actuelle;
                    }
                }

                /* Collision balle / raquette */
                float balle_gauche = balle_x - balle_rayon;
                float balle_droite = balle_x + balle_rayon;
                float balle_haut = balle_y - balle_rayon;
                float balle_bas = balle_y + balle_rayon;

                int touche_raquette_x = (balle_droite >= raquette_x) && (balle_gauche <= raquette_x + raquette_w);
                int touche_raquette_y = (balle_bas >= raquette_y) && (balle_haut <= raquette_y + raquette_h);

                if (touche_raquette_x && touche_raquette_y && balle_vy > 0.0f) {
                    float impact = (balle_x - (raquette_x + raquette_w / 2.0f)) / (raquette_w / 2.0f);
                    float vy_actuelle = calculer_vitesse_y(nb_impacts);
                    float vx_base = VITESSE_INITIALE_X + (vy_actuelle - VITESSE_INITIALE_Y) * 0.85f;

                    if (impact < -1.0f) impact = -1.0f;
                    if (impact > 1.0f) impact = 1.0f;

                    balle_y = raquette_y - (float)balle_rayon - 1.0f;
                    balle_vx = impact * (vx_base * 1.25f);
                    if (balle_vx > -1.4f && balle_vx < 1.4f) {
                        balle_vx = (impact >= 0.0f) ? 1.6f : -1.6f;
                    }
                    balle_vy = -vy_actuelle;
                }

                /* Collision balle / briques et acceleration progressive */
                for (i = 0; i < LIGNES_BRIQUES; i++) {
                    for (j = 0; j < COLONNES_BRIQUES; j++) {
                        if (pv_briques[i][j] > 0) {
                            float bx = (float)(marge_gauche + j * (brique_w + brique_espace));
                            float by = (float)(marge_haut + i * (brique_h + brique_espace));
                            float bw = (float)brique_w;
                            float bh = (float)brique_h;

                            int col_x = (balle_droite >= bx) && (balle_gauche <= bx + bw);
                            int col_y = (balle_bas >= by) && (balle_haut <= by + bh);

                            if (col_x && col_y) {
                                float dir_x = (balle_vx >= 0.0f) ? 1.0f : -1.0f;
                                float dir_y = (balle_vy >= 0.0f) ? -1.0f : 1.0f;
                                float nouvelle_vy;
                                float ratio_vx;

                                pv_briques[i][j]--;
                                nb_impacts++;
                                score += 20;

                                nouvelle_vy = calculer_vitesse_y(nb_impacts);
                                ratio_vx = nouvelle_vy / VITESSE_INITIALE_Y;
                                balle_vx = dir_x * (VITESSE_INITIALE_X * ratio_vx);
                                balle_vy = dir_y * nouvelle_vy;

                                if (pv_briques[i][j] == 0) {
                                    briques_actives--;
                                    score += 30;
                                }

                                if (briques_actives <= 0) {
                                    briques_actives = 0;
                                    etat_jeu = ETAT_VICTOIRE;
                                }
                                break;
                            }
                        }
                    }
                    if (etat_jeu == ETAT_VICTOIRE) {
                        break;
                    }
                }
            }
        }

        /* Titre de la fenetre */
        snprintf(
            titre_fenetre, sizeof(titre_fenetre),
            "Casse-Briques | Score: %d | Vitesse: x%.2f | Vies: %d",
            score, calculer_vitesse_y(nb_impacts) / VITESSE_INITIALE_Y, vies
        );
        SDL_SetWindowTitle(window, titre_fenetre);

        /* 6. Rendu esthetique */
        dessiner_fond_degrade(renderer, fond_haut, fond_bas);

        if (etat_jeu == ETAT_ACCUEIL) {
            /* Etoiles decoratives en arriere-plan */
            int etoiles_x[14] = { 55, 110, 720, 755, 80, 710, 145, 665, 45, 765, 190, 610, 95, 735 };
            int etoiles_y[14] = { 65, 140, 75, 180, 320, 340, 490, 510, 540, 460, 45, 50, 230, 260 };
            int e;
            for (e = 0; e < 14; e++) {
                SDL_SetRenderDrawColor(renderer, 130, 175, 245, 255);
                SDL_Rect etoile = { etoiles_x[e], etoiles_y[e], 3, 3 };
                SDL_RenderFillRect(renderer, &etoile);
            }

            /* Ombre et panneau central moderne */
            SDL_Rect ombre_carte = { 98, 72, 620, 460 };
            SDL_SetRenderDrawColor(renderer, 8, 11, 24, 255);
            SDL_RenderFillRect(renderer, &ombre_carte);

            SDL_Rect panneau = { 90, 64, 620, 460 };
            SDL_SetRenderDrawColor(renderer, 24, 32, 62, 255);
            SDL_RenderFillRect(renderer, &panneau);

            /* Double cadre lumineux et coins accentues */
            SDL_SetRenderDrawColor(renderer, 85, 175, 255, 255);
            SDL_RenderDrawRect(renderer, &panneau);

            SDL_Rect cadre_interieur = { 102, 76, 596, 436 };
            SDL_SetRenderDrawColor(renderer, 55, 105, 175, 255);
            SDL_RenderDrawRect(renderer, &cadre_interieur);

            /* Coins decoratifs cyan */
            SDL_SetRenderDrawColor(renderer, 110, 225, 255, 255);
            SDL_Rect coin_hg = { 87, 61, 14, 14 };
            SDL_Rect coin_hd = { 699, 61, 14, 14 };
            SDL_Rect coin_bg = { 87, 513, 14, 14 };
            SDL_Rect coin_bd = { 699, 513, 14, 14 };
            SDL_RenderFillRect(renderer, &coin_hg);
            SDL_RenderFillRect(renderer, &coin_hd);
            SDL_RenderFillRect(renderer, &coin_bg);
            SDL_RenderFillRect(renderer, &coin_bd);

            /* Titre principal avec ombre portee */
            const char *titre_jeu = "CASSE-BRIQUES";
            dessiner_texte_ombre(renderer, titre_jeu, (LARGEUR - largeur_texte(titre_jeu, 5)) / 2, 102, 5, blanc);

            const char *sous_titre = "EDITION ARCADE";
            dessiner_texte(renderer, sous_titre, (LARGEUR - largeur_texte(sous_titre, 2)) / 2, 150, 2, cyan);

            /* Ligne de separation avec losange central */
            SDL_SetRenderDrawColor(renderer, 70, 140, 220, 255);
            SDL_RenderDrawLine(renderer, 155, 178, 385, 178);
            SDL_RenderDrawLine(renderer, 415, 178, 645, 178);
            SDL_Rect centre_ligne = { 396, 174, 8, 8 };
            SDL_SetRenderDrawColor(renderer, 255, 190, 60, 255);
            SDL_RenderFillRect(renderer, &centre_ligne);

            /* Cartes de demonstration des 3 types de briques */
            SDL_Rect demo_1 = { 155, 206, 145, 32 };
            dessiner_brique_esthetique(renderer, demo_1, 3);
            dessiner_texte(renderer, "3 COUPS", 155 + (145 - largeur_texte("3 COUPS", 2)) / 2, 246, 2, gris_clair);

            SDL_Rect demo_2 = { 327, 206, 145, 32 };
            dessiner_brique_esthetique(renderer, demo_2, 2);
            dessiner_texte(renderer, "2 COUPS", 327 + (145 - largeur_texte("2 COUPS", 2)) / 2, 246, 2, gris_clair);

            SDL_Rect demo_3 = { 499, 206, 145, 32 };
            dessiner_brique_esthetique(renderer, demo_3, 1);
            dessiner_texte(renderer, "1 COUP", 499 + (145 - largeur_texte("1 COUP", 2)) / 2, 246, 2, gris_clair);

            /* Illustration centrale : raquette + balle lumineuse */
            SDL_Rect demo_raquette = { 335, 336, 130, 16 };
            dessiner_raquette_esthetique(renderer, demo_raquette);
            dessiner_balle_esthetique(renderer, 400, 308, 12);

            /* Bouton principal interactif ENTREE */
            int survol_entree = point_dans_rect(souris_x, souris_y, btn_entree_accueil);
            dessiner_bouton_esthetique(
                renderer, btn_entree_accueil,
                btn_vert, btn_vert_hover, vert_clair,
                "ENTREE", 4, blanc, survol_entree
            );

            const char *txt_aide = "SOURIS : DEPLACER  |  CLIC : LANCER";
            dessiner_texte(renderer, txt_aide, (LARGEUR - largeur_texte(txt_aide, 2)) / 2, 474, 2, gris_clair);
        } else {
            /* Barre superieure d'interface (HUD) */
            SDL_Rect barre_haut = { 0, 0, LARGEUR, 54 };
            SDL_SetRenderDrawColor(renderer, 18, 25, 48, 255);
            SDL_RenderFillRect(renderer, &barre_haut);

            SDL_SetRenderDrawColor(renderer, 75, 135, 210, 255);
            SDL_RenderDrawLine(renderer, 0, 54, LARGEUR, 54);

            /* Vies restantes en haut a gauche */
            for (i = 0; i < vies; i++) {
                SDL_SetRenderDrawColor(renderer, 255, 75, 105, 255);
                dessiner_cercle_plein(renderer, 30 + i * 26, 27, 8);
                SDL_SetRenderDrawColor(renderer, 255, 195, 205, 255);
                dessiner_cercle_plein(renderer, 28 + i * 26, 25, 2);
            }

            /* Bouton PAUSE interactif en haut au centre */
            int survol_pause = (etat_jeu == ETAT_JEU) && point_dans_rect(souris_x, souris_y, btn_pause_haut);
            dessiner_bouton_esthetique(
                renderer, btn_pause_haut,
                btn_bleu, btn_bleu_hover, cyan,
                "PAUSE", 2, blanc, survol_pause
            );

            /* Score et multiplicateur de vitesse en haut a droite */
            snprintf(
                texte_hud, sizeof(texte_hud),
                "SCORE:%d  VIT:X%.1f",
                score, calculer_vitesse_y(nb_impacts) / VITESSE_INITIALE_Y
            );
            dessiner_texte(renderer, texte_hud, LARGEUR - largeur_texte(texte_hud, 2) - 20, 20, 2, blanc);

            /* Dessin des briques actives */
            for (i = 0; i < LIGNES_BRIQUES; i++) {
                for (j = 0; j < COLONNES_BRIQUES; j++) {
                    if (pv_briques[i][j] > 0) {
                        SDL_Rect rect_brique = {
                            marge_gauche + j * (brique_w + brique_espace),
                            marge_haut + i * (brique_h + brique_espace),
                            brique_w,
                            brique_h
                        };
                        dessiner_brique_esthetique(renderer, rect_brique, pv_briques[i][j]);
                    }
                }
            }

            /* Dessin de la raquette */
            SDL_Rect rect_raquette = {
                (int)raquette_x,
                (int)raquette_y,
                (int)raquette_w,
                (int)raquette_h
            };
            dessiner_raquette_esthetique(renderer, rect_raquette);

            /* Dessin de la balle ronde */
            dessiner_balle_esthetique(renderer, (int)balle_x, (int)balle_y, balle_rayon);

            /* Fenetre de PAUSE */
            if (etat_jeu == ETAT_PAUSE) {
                SDL_Rect ombre_p = { 173, 193, 466, 195 };
                SDL_SetRenderDrawColor(renderer, 8, 10, 22, 255);
                SDL_RenderFillRect(renderer, &ombre_p);

                SDL_Rect carte_pause = { 165, 185, 470, 195 };
                SDL_Rect bord_pause  = { 175, 195, 450, 175 };

                SDL_SetRenderDrawColor(renderer, 22, 34, 66, 255);
                SDL_RenderFillRect(renderer, &carte_pause);
                SDL_SetRenderDrawColor(renderer, 110, 215, 255, 255);
                SDL_RenderDrawRect(renderer, &carte_pause);
                SDL_RenderDrawRect(renderer, &bord_pause);

                const char *titre_pause = "PAUSE";
                dessiner_texte_ombre(renderer, titre_pause, (LARGEUR - largeur_texte(titre_pause, 4)) / 2, 222, 4, cyan);

                int survol_rep = point_dans_rect(souris_x, souris_y, btn_reprendre);
                int survol_rej_p = point_dans_rect(souris_x, souris_y, btn_rejouer_pause);

                dessiner_bouton_esthetique(
                    renderer, btn_reprendre,
                    btn_vert, btn_vert_hover, vert_clair,
                    "REPRENDRE", 2, blanc, survol_rep
                );
                dessiner_bouton_esthetique(
                    renderer, btn_rejouer_pause,
                    btn_orange, btn_orange_hov, jaune,
                    "REJOUER", 2, blanc, survol_rej_p
                );
            }
            /* Fenetre de VICTOIRE ou GAME OVER */
            else if (etat_jeu == ETAT_VICTOIRE || etat_jeu == ETAT_GAME_OVER) {
                SDL_Rect ombre_f = { 158, 183, 496, 225 };
                SDL_SetRenderDrawColor(renderer, 8, 10, 22, 255);
                SDL_RenderFillRect(renderer, &ombre_f);

                SDL_Rect carte_fin = { 150, 175, 500, 225 };
                SDL_Rect bord_fin  = { 160, 185, 480, 205 };

                if (etat_jeu == ETAT_VICTOIRE) {
                    SDL_SetRenderDrawColor(renderer, 22, 82, 50, 255);
                    SDL_RenderFillRect(renderer, &carte_fin);
                    SDL_SetRenderDrawColor(renderer, 130, 248, 165, 255);
                    SDL_RenderDrawRect(renderer, &carte_fin);
                    SDL_RenderDrawRect(renderer, &bord_fin);

                    const char *titre_fin = "VICTOIRE";
                    dessiner_texte_ombre(renderer, titre_fin, (LARGEUR - largeur_texte(titre_fin, 4)) / 2, 212, 4, vert_clair);
                } else {
                    SDL_SetRenderDrawColor(renderer, 95, 22, 36, 255);
                    SDL_RenderFillRect(renderer, &carte_fin);
                    SDL_SetRenderDrawColor(renderer, 255, 120, 135, 255);
                    SDL_RenderDrawRect(renderer, &carte_fin);
                    SDL_RenderDrawRect(renderer, &bord_fin);

                    const char *titre_fin = "GAME OVER";
                    dessiner_texte_ombre(renderer, titre_fin, (LARGEUR - largeur_texte(titre_fin, 4)) / 2, 212, 4, rouge_clair);
                }

                char ligne_score_fin[64];
                snprintf(ligne_score_fin, sizeof(ligne_score_fin), "SCORE FINAL : %d", score);
                dessiner_texte(renderer, ligne_score_fin, (LARGEUR - largeur_texte(ligne_score_fin, 2)) / 2, 272, 2, jaune);

                int survol_rej = point_dans_rect(souris_x, souris_y, btn_rejouer_fin);
                dessiner_bouton_esthetique(
                    renderer, btn_rejouer_fin,
                    btn_vert, btn_vert_hover, vert_clair,
                    "REJOUER", 3, blanc, survol_rej
                );
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    /* 7. Liberation des ressources */
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
