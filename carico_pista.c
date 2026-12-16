#include <stdio.h>
#include <stdlib.h>  // Per malloc()
#include <math.h>

#define WIDTH 5801
#define HEIGHT 3701

#define SPESSORE_CORDOLO 20

// Dichiarazioni delle funzioni
void matrice_cerchio(int centro[2], int raggio_int, int spessore_pista, int **matrix);
void matrice_ellisse(int centro[2], int a_int, int b_int, int spessore_pista, int **matrix);
void matrice_autodromo(int centro[2], int a, int raggio, int spessore_pista, int **matrix);

double square_distance(double a, double b){   //to compute the cartesian distance between two points
    return a*a + b*b;
}

void create_and_save_matrix() {
    // Alloca memoria dinamica per la matrice
    int centro[2]={(WIDTH-1)/2,(HEIGHT-1)/2};
    int raggio_int=750; //per generare pista circolare
    int spessore_pista=400;
    int a_int=750; //a e b dell'ellisse interno: per esterno aggiungi spessore
    int b_int=500;

    int **matrix = (int **)malloc(HEIGHT * sizeof(int *));
    if (matrix == NULL) {
        printf("Error allocating memory!\n");
        return;
    }

    for (int i = 0; i < HEIGHT; i++) {
        matrix[i] = (int *)malloc(WIDTH * sizeof(int));
        if (matrix[i] == NULL) {
            printf("Error allocating memory!\n");
            return;
        }
    }

    // Inizializza gli elementi della matrice a cerchio
    matrice_autodromo(centro,a_int,raggio_int,spessore_pista,matrix);

    // Crea e salva la matrice su file
    FILE *file = fopen("autodromo_cordolato.txt", "w");
    if (file == NULL) {
        printf("Error opening file!\n");
        return;
    }

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            fprintf(file, "%d ", matrix[i][j]);
        }
        fprintf(file, "\n");
    }

    fclose(file);

    // Libera la memoria allocata
    for (int i = 0; i < HEIGHT; i++) {
        free(matrix[i]);
    }
    free(matrix);
}

void matrice_cerchio(int centro[2], int raggio_int, int spessore_pista, int **matrix){
    // Inizializza gli elementi della matrice a cerchio
    int raggio_ext=raggio_int + spessore_pista;
    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            if ((square_distance(i-centro[1],j-centro[0])<=raggio_ext*raggio_ext) && (square_distance(i-centro[1],j-centro[0]) >= raggio_int*raggio_int))
            {
                matrix[i][j] = 1;
            }
            if ((square_distance(i-centro[1],j-centro[0]) < raggio_int*raggio_int) && 
                (square_distance(i-centro[1],j-centro[0]) > (raggio_int - SPESSORE_CORDOLO) * (raggio_int - SPESSORE_CORDOLO))) {
                if (j % 48 >= 0 && j % 48 <= 23) {
                    matrix[i][j] = 2;
                } else {
                    matrix[i][j] = 3;
                }
            }
            if ((square_distance(i-centro[1],j-centro[0]) > raggio_ext*raggio_ext) && 
                (square_distance(i-centro[1],j-centro[0]) <= (raggio_ext + SPESSORE_CORDOLO) * (raggio_ext + SPESSORE_CORDOLO))) {
                    if (j % 48 >= 0 && j % 48 <= 23) {
                        matrix[i][j] = 2;
                    } else {
                        matrix[i][j] = 3;
                    }
            }
        }
    }
}

void matrice_ellisse(int centro[2], int a_int, int b_int, int spessore_pista, int **matrix)
{
    // Inizializza gli elementi della matrice a ellissi
    
    int a_ext = a_int + spessore_pista;
    int b_ext = b_int + spessore_pista;

    //ora modifico la matrice mettendo 1 tra l'ellissi esterna e quella interna

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            double x = j - centro[0];
            double y = i - centro[1];
            double ellipse_ext = (x * x) / (a_ext * a_ext) + (y * y) / (b_ext * b_ext);
            double ellipse_int = (x * x) / (a_int * a_int) + (y * y) / (b_int * b_int);
            if (ellipse_ext <= 1 && ellipse_int >= 1) {
                matrix[i][j] = 1;
            } else {
                matrix[i][j] = 0;
            }
        }
    }

}

void matrice_autodromo(int centro[2],int a, int raggio, int spessore_pista, int **matrix){

    int centro1[2] = {centro[0] - a, centro[1]};
    int centro2[2] = {centro[0] + a, centro[1]};

    matrice_cerchio(centro1,raggio,spessore_pista,matrix);
    matrice_cerchio(centro2,raggio,spessore_pista,matrix);
    
    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            if (centro1[0] < j && centro2[0] > j)
            {
                matrix[i][j] = 0;

                if (i > (centro[1] - raggio - spessore_pista) && i < (centro[1] + raggio + spessore_pista))
                {
                    matrix[i][j] = 1;
                }

                if (i > (centro[1] - raggio - spessore_pista - SPESSORE_CORDOLO) && i <= (centro[1] - raggio - spessore_pista))
                {
                    if (j % 48 >= 0 && j % 48 <= 23) {
                        matrix[i][j] = 2;
                    } else {
                        matrix[i][j] = 3;
                    }
                }

                if (i < (centro[1] + raggio + spessore_pista + SPESSORE_CORDOLO) && i >= (centro[1] + raggio + spessore_pista))
                {
                    if (j % 48 >= 0 && j % 48 <= 23) {
                        matrix[i][j] = 2;
                    } else {
                        matrix[i][j] = 3;
                    }
                }

                if (i > (centro[1] - raggio) && i < (centro[1] + raggio ))
                {
                    if (j % 48 >= 0 && j % 48 <= 23) {
                        matrix[i][j] = 2;
                    } else {
                        matrix[i][j] = 3;
                    }
                }
                   
                if (i >= (centro[1] - raggio + SPESSORE_CORDOLO) && i <= (centro[1] + raggio - SPESSORE_CORDOLO))
                {   if (j % 150 >= 0 && j % 48 <= 12 && i % 150 >= 0 && i % 150 <= 12) {
                        matrix[i][j] = 4;
                    } else {
                        matrix[i][j] = 0;
                    }
                }                
            }
        }
    }
};

int main() {
    create_and_save_matrix();

    return 0;
}
