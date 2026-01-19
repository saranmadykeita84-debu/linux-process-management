#include <iostream>  // pour le cout et cin
#include <vector>    // pour utiliser les tableaux dynamiques (vector)
#include <string>    // pour utiliser les chaînes de caractères (string)
#include <fstream>   // pour lire/écrire dans des fichiers
#include <unistd.h>  // pour le fork(), le execvp()et le  getpid()
#include <string.h>  // pour le strtok(),le  strcmp()et le strdup()
#include <sys/wait.h> // pour le waitpid()
#include <cstdlib>   // pour  le atoi(), le exit() et le rand()
#include <ctime>     // pour le time() (utilisé avec srand()) 
#include <chrono>    // pour mesurer le temps d’exécution

using namespace std;   // permet d'évite d’écrire std:: partout

struct HistoryEntry {
    string command;  // pour la saisie de commandes
    pid_t pid;  // pour l'identifiant du processus associé
};

//  Permet d'exécuter une commande et récupérer son PID
pid_t executeCommand(const string &cmd) {
    vector<char*> args;         // le tableau d’arguments pour execvp
    char *command = strdup(cmd.c_str()); // pour la copie modifiable de la commande
    char *prog = strtok(command, " ");   // il sépare le premier mot (programme)
    char *tmp = prog; // il sert généralement à parcourir la chaîne sans perdre l’adresse d’origine stockée dans prog.

    while(tmp != NULL) {
        args.push_back(tmp); // il sert à ajouter chaque mot de la commande
        tmp = strtok(NULL, " ");  // il permet de continuer le découpage
    }
    args.push_back(NULL); // c'est le dernier élément NULL (requis pour execvp)

    pid_t kidpid = fork();  // permet de créer un processus enfant
    if(kidpid == 0) {   // si on est dans l’enfant
        execvp(prog, args.data()); // il exécute la commande
        perror("execvp failed"); // si exec échoue
        exit(1);  // il quitte l’enfant
    }
    else if(kidpid > 0) {  // si on est dans le parent
        waitpid(kidpid, 0, 0); // il attend la fin du processus enfant
    }
    else {
        perror("fork failed"); // c'est pour l'erreur de fork
    }

    free(command); // il permet de libère la mémoire allouée par strdup
    return kidpid; // il sert a retourne le PID du processus enfant
}

// Permet de lancer une instance automatique avec génération d'historique
void runInstance(int instance, int nbCmds) {
     // === Début chrono ===
    auto start = chrono::high_resolution_clock::now();
    srand(time(NULL)); // il permet d'initialiser le générateur aléatoire
    vector<string> commands = { // ici c'est la liste de commandes possibles
        "ls -l", "ls -a", "pwd", "ls"
    };

    vector<HistoryEntry> history; //il permet de creer  l'historique circulaire 5 dernières commandes
    string instanceFile = "instance" + to_string(instance) + ".txt"; // il nous sert à construire dynamiquement le nom d’un fichier en fonction de la valeur de la variable instance.
    ofstream allFile(instanceFile, ios::trunc); // c'est le fichier qui garde toute les commandes

    for(int i=1; i<=nbCmds; i++) { //c'est la  boucle sur le nombre de commandes
        string cmd = commands[rand() % commands.size()]; //c'est la  commande aléatoire
        pid_t pid = executeCommand(cmd); // il sert a exécuter la commande

        // Pour  ajouter dans historique
        history.push_back({cmd, pid});
        if(history.size() > 5) history.erase(history.begin()); //Pour  garder max 5 dernières commande

        // Pour ecrire toutes les commandes dans instanceX.txt
        allFile << i << "\t" << cmd << "\tPID: " << pid << endl;

        // Pour générer les fichiers historiques aux intervalles corrects
        bool saveHist = false; // pour créer un booléen qui servira de drapeau (par défaut faux : pas de sauvegarde)
        string histFile; // c'est chaîne qui contiendra le nom du fichier d’historique à générer
        if(instance == 1 && (i == 50 || i == 100)) { // Si on est dans l’instance 1 et que i vaut 50 ou 100
            saveHist = true; // On active le drapeau pour dire qu’il faut sauvegarder l’historique
            histFile = "historique1_" + to_string(i) + ".txt"; // On construit le nom du fichier historique (ex : "historique1_50.txt")
        }
        else if(instance == 2 && (i % 100 == 0)) { // Sinon, si on est dans l’instance 2 et que i est un multiple de 100
            saveHist = true; // On active aussi le drapeau pour sauvegarder l’historique
            histFile = "historique2_" + to_string(i) + ".txt"; // On construit le nom du fichier historique (ex : "historique2_200.txt")
        }

        if(saveHist) { // Si le drapeau saveHist est vrai → on doit sauvegarder un fichier historique
            ofstream file(histFile, ios::trunc); // On ouvre un fichier avec le nom construit précédemment (histFile)
            int start = max(0, (int)history.size() - 5); // ici on garder les 5 dernières
            for(int j=start; j<history.size(); j++) { // ici On parcourt l’historique à partir de "start" jusqu’à la fin
                file << (i - (history.size()-1) + j - start)  // ici nous permet d'ecrit le numéro de la commande
                     << "\t" << history[j].command  //c'est pour  Écrire la commande exécutée
                     << "\tPID: " << history[j].pid << endl;  // pour Écrire le PID associé
            }
            file.close(); // permet de Fermer  le fichier pour enregistrer les données
        }
    }

    allFile.close();  // pour la fermeture du  fichier global

     // === Fin chrono ===
    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end - start;

    if(instance == 1) {
        ofstream timeFile("instance1_time.txt", ios::trunc);
        timeFile << "Temps d'exécution instance 1 : " << elapsed.count() << " secondes" << endl;
        timeFile.close();
    }
    else if(instance == 2) {
        ofstream timeFile("instance2_time.txt", ios::trunc);
        timeFile << "Temps d'exécution instance 2 : " << elapsed.count() << " secondes" << endl;
        timeFile.close();
    }
    
    cout << "Instance " << instance << " terminée ! Fichiers générés : "   // il Affiche un message de confirmation
         << instanceFile << " et historiques correspondants." << endl; // avec le nom du fichier généré et ses historiques

}

// pour le Terminal interactif
void terminalInteractif() {
    vector<HistoryEntry> history; // pour sauvegarder les commandes
    int cmdCount = 0; // pour le compteur de commandes

    while(true) { // boucle infinie (jusqu'à "stop")
        cout << "Rachid ,Sanoussy and Keita< "; // invite de commande avec les noms de participant
        string command;
        getline(cin, command); // pour lire la commande saisie

        if(command.empty()) continue; // il permet d'ignorer les  lignes vide

        vector<char*> args;  // permet de découper la commande
        char* prog = strtok((char*)command.c_str(), " ");  //permet de Découpe la chaîne "command" au premier espace et récupère le premier mot (le programme à exécuter)
        char* tmp = prog;  // permet de Sauvegarde ce pointeur dans tmp pour l'utiliser dans la boucle suivante

        while ( tmp != NULL ) { // Tant qu’il reste des morceaux de texte à découper
            args.push_back(tmp); // il Ajouter le mot courant (tmp) dans le vecteur args
            tmp = strtok( NULL, " " ); //et il  Récupérer le mot suivant (séparé par un espace), ou NULL si fini
        }    
        cout<<"==============> REPONSE<============"<<endl;

        // Commande stop
        if(strcmp(args[0], "stop") == 0) { // si l’utilisateur tape "stop"
            cout << "Fermeture du terminal..." << endl;
            return; // on a une sortie de la boucle
        }

        // pour la Commande historique 
        if(strcmp(args[0], "historique") == 0) { // Si la commande saisie est "historique"
            cout << "\n=== 5 dernières commandes ===\n"; // il Affiche l’en-tête de l’historique
            int start = max(0, (int)history.size() - 5); // Calculer l’indice de départ pour afficher au plus 5 dernières commandes
            for(int i = start; i < history.size(); i++) {  // Boucle sur les commandes à afficher
                cout << (i+1) << " " << history[i].command  //il  Affiche le numéro et le texte de la commande
                     << " (PID: " << history[i].pid << ")" << endl; //et il  Affiche le PID associé
            }
            cout << "=============================\n"; // Permet D'afficher la ligne de séparation
            continue; // Passe à l’itération suivante de la boucle while du terminal
        }

        // Commande instance automatique
        if(strcmp(args[0], "instance") == 0 && args.size() >= 2) {// Si la commande est "instance" et qu’un argument est fourni
            int choix = atoi(args[1]); // Convertit le deuxième argument en entier pour choisir l’instance
            if(choix == 1) runInstance(1, 100); // Si choix = 1, lancer l’instance 1 avec 100 commandes
            else if(choix == 2) runInstance(2, 500); // Si choix = 2, lancer l’instance 2 avec 500 commandes
            else cout << "Choix d'instance invalide !" << endl; // Sinon, afficher un message d’erreur
            continue; // Passer à l’itération suivante de la boucle while du terminal
        }

        // pour Vérifier si le dernier argument est "&"
        bool background = false; // permet l'initialisation du drapeau pour savoir si la commande doit s’exécuter en arrière-plan
        if(!args.empty() && args.back() && strcmp(args.back(), "&") == 0) { // il Vérifie si le dernier argument est "&"
            background = true; // permet d'activer le drapeau pour indiquer une exécution en arrière-plan
            args.pop_back(); // il permet de Supprimer le "&" de la liste des arguments avant d’exécuter la commande
        }

        // il permet de Préparer argv pour execvp
        char** argv = new char*[args.size()+1];  // il crée un tableau de pointeurs de caractères pour passer à execvp
        for ( int k = 0; k < args.size(); k++ ) argv[k] = args[k]; //il  remplit le tableau avec les arguments de la commande
        argv[args.size()] = NULL; // il ajoute un pointeur NULL à la fin (obligatoire pour execvp)

        pid_t kidpid = fork(); // pour la création du processus enfant
        if(kidpid < 0) { // Si fork échoue
            perror("Could not fork"); // il Affiche l’erreur
            delete[] argv; //il  Libère la mémoire allouée pour argv
            return; // et il Quitte la fonction
        }
        else if (kidpid == 0) { // pour le processus enfant 
            execvp(prog, argv);
            perror("execvp failed"); // il permet  d'exécuter la commande
            exit(1);
        }
        else { // Pour le processus parent
            if(!background) waitpid(kidpid, 0, 0); // il attend si pas "&"
            else cout << "[Background PID: " << kidpid << "]" << endl; // Si la commande s’exécute en arrière-plan, affiche le PID du processus enfant

            // il ajoute la commande + PID dans l’historique
            string fullCmd = ""; // il Initialise une chaîne vide pour reconstruire la commande complète
            for(int i=0; i < args.size(); i++) fullCmd += string(args[i]) + " "; // il Concatène tous les arguments pour reformer la commande saisie
            cmdCount++; // il Incrémente le compteur total de commandes
            history.push_back({fullCmd, kidpid}); // il Ajoute la commande et son PID à l’historique
            if(history.size() > 5) history.erase(history.begin());// Si plus de 5 commandes, supprime la plus ancienne pour garder un historique circulaire

            // pour la Réécriture du fichier historique
            ofstream file("historique.txt", ios::trunc);  // il Ouvre (ou crée) le fichier "historique.txt" en écrasant l’ancien contenu
            if(file.is_open()) { // il permet de Vérifier que le fichier est bien ouvert
                int num = cmdCount - (history.size() - 1); // il Calcule le numéro de la première commande à écrire pour que le suivi soit correct
                for(int i = 0; i < history.size(); i++) { // il Parcourt l’historique des commandes
                    file << (num+i) << "\t" // il permet d'ecrire le numéro de la commande
                         << history[i].command << "\tPID: "  // il Écrit le texte de la commande et son PID
                         << history[i].pid << endl; 
                }
                file.close(); // Ferme le fichier pour sauvegarder les données
            }
        }
        cout<<"==================================="<< endl;

        delete[] argv; // libération mémoire
    }
}

void AfficherNomParticipant()
{
    cout <<"=============================================" << endl;
    cout <<"||  Date de creation:         01/12/2024   ||" << endl;
    cout <<"||  Date de Modification:    04/12/2024    ||" << endl;
    cout <<"||  Travail realise par:                   ||" << endl;
    cout <<"||  DIALLO THIERNO RASSID -> DIAT10010001  ||" << endl;
    cout <<"||  BAH MAMADOU SANOUSSY  -> BAHM02080500  ||" << endl;
    cout <<"||  KEITA SARAN MADY      -> KEIS02060000  ||" << endl;
    cout <<"=============================================" << endl;
    cout << endl;

}

//  Main
int main() {
    cout << "Bienvenue dans notre terminal interactif !\n";
    cout << "Tapez vos commandes normalement.\n";
    cout << "Pour lancer une instance automatique, utilisez : instance 1 ou instance 2\n";
    cout << "Tapez stop pour quitter.\n\n";

    AfficherNomParticipant(); //Affichage des elements du groupe

    terminalInteractif();  // lancer le terminal
 
    return 0;
}
