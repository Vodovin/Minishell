// gcc -Wall -Wextra test.c libparser.a –o test -static
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "parser.h"
#include <signal.h>




struct job
{
	char lineaTexto[1024];
	pid_t *pids;
	int numCommands;
};
struct job *jobs;
int jobsSize = 1;
int currentJob = 0;




void funcionManejadora()
{
	if (jobs[currentJob].pids != NULL)
	{ // Se ha hecho un fg y el current job ha pasado del backgorund al foreground, finalizar los processos
    	for (int i = 0; i < jobs[currentJob].numCommands; i++)
    	{
        	kill(jobs[currentJob].pids[i], 9);
    	}
	}
}




int eliminarJob(int job)
{




	free(jobs[job].pids);




	jobs[job].pids = NULL;
	jobsSize--;




	struct job *tempjobs = (struct job *)malloc(sizeof(struct job) * jobsSize);




	if (tempjobs == NULL)
	{
    	fprintf(stderr, "Error: no se pudo reservar memoria.\n");
    	exit(-1);
	}
	for (int j = 0; j < (jobsSize); j++)
	{
    	if (j < job)
    	{
        	tempjobs[j] = jobs[j];
    	}
    	else
    	{
        	tempjobs[j] = jobs[j + 1];
    	}
	}
	free(jobs);
	jobs = tempjobs;




	return jobsSize;
}




int comandoCD(int argc, char* directorioObjetivo, char *HOME)
{
	if (argc == 1)
	{
    	chdir(HOME);
	}
	else
	{
    	chdir(directorioObjetivo);
	}
	char directorioActual[1024];
	getcwd(directorioActual, 1024);




	printf("%s \n", directorioActual);
	printf("msh > ");




	return 0;
}




int comandoJobs()
{
	for (int i = 0; i < currentJob; i++)
	{
    	printf("[%d] \t\t%s\n", i, jobs[i].lineaTexto);
	}
	return 0;
}




int comandoFG(int job)
{
	if (job < 0 || job >= jobsSize - 1)
	{
    	fprintf(stderr, "Error: %d trabajo no existente o ya terminado.\n", job);
    	return (jobsSize - 1); // No ha cambiado el current job
	}




	printf("Ejecutando en primer plano el mandato: %s\n", jobs[job].lineaTexto);
	currentJob = job;




	for (int i = 0; i < jobs[currentJob].numCommands; i++)
	{
    	pid_t result = waitpid(jobs[currentJob].pids[i], NULL, 0);
    	if (result == -1)
    	{
        	fprintf(stderr, "Error: error en waitpid.\n");
        	exit(-1);
    	}
	}
	// Ya ha terminado el mandato
	jobsSize = eliminarJob(job);




	return (jobsSize - 1);
}
int gestionarBackground()
{
	for (int i = 0; i < (jobsSize - 1); i++)
	{




    	int status;
    	// Comprobar si ha terminado
    	pid_t result = waitpid(jobs[i].pids[jobs[i].numCommands - 1], &status, WNOHANG);




    	if (result == 0)
    	{
        	continue; // No ha terminado
    	}
    	else if (result == -1)
    	{
        	fprintf(stderr, "Error: error en waitpid.\n");
        	exit(-1);
    	}
    	else
    	{ // El proceso ha terminado
        	if (WIFEXITED(status))
        	{ // el proceso ha terminado bien
            	fprintf(stderr, "Done\t\t%s\n", jobs[i].lineaTexto);
        	}
        	else
        	{
            	printf("Error: Terminado de manera inesperada\t\t%s\n", jobs[i].lineaTexto);
        	}




        	for (int j = 0; j < jobs[i].numCommands; j++)
        	{
            	waitpid(jobs[i].pids[j], NULL, 0);

        	} // Que no se queden zombies




        	jobsSize = eliminarJob(i);
        	i--;
    	}




    	// no hacer nada si no
	}
	return (jobsSize - 1); // Nuevo currentJob
}




int main(void)
{
	// Variable HOME
	char HOME[1024];
	strcpy(HOME, getenv("HOME"));




	// Mandatos
	char buf[1024];
	tline *line;




	pid_t pid;
	// Pipes
	int p[2];
	int entradaTemp;
	// Señales utiles
	signal(SIGINT, funcionManejadora);
	signal(SIGQUIT, funcionManejadora);




	// int currentJob = 0; //Ahora es global para matar un proceso traido por fg
	jobs = (struct job *)malloc(sizeof(struct job));




	printf("msh > ");
	while (fgets(buf, 1024, stdin))
	{
    	line = tokenize(buf);
    	if (line == NULL || line->ncommands == 0)
    	{
        	printf("msh > ");
        	currentJob = gestionarBackground();
        	continue;
    	}




    	// Caso de que solo sea un comando para "cd", "jobs" , "fg" y "exit"
    	if (line->ncommands == 1)
    	{
        	// Mandato "cd"
        	if (strcmp(line->commands[0].argv[0], "cd") == 0)
        	{




            	if (line->commands[0].argc <= 2)
            	{
                	comandoCD(line->commands[0].argc, line->commands[0].argv[1], HOME);
            	}
            	else
            	{
                	fprintf(stderr, "Error: mal uso del mandato cd.\nUso: cd directorio\n");
            	}




            	currentJob = gestionarBackground();
            	continue;
        	}
        	else if (strcmp(line->commands[0].argv[0], "fg") == 0)
        	{
            	// Hacer el fg
            	if (line->commands[0].argc == 2)
            	{
                	currentJob = comandoFG(atoi(line->commands[0].argv[1]));
            	}
            	else
            	{
                	fprintf(stderr, "Error: mal uso del mandato fg.\nUso: fg #job\n");
            	}




            	currentJob = gestionarBackground();
            	printf("msh > ");
            	continue;
        	}
        	else if (strcmp(line->commands[0].argv[0], "jobs") == 0)
        	{
            	// Hacer el jobs
            	comandoJobs();
            	currentJob = gestionarBackground();
            	printf("msh > ");
            	continue;
        	}
        	else if (strcmp(line->commands[0].argv[0], "exit") == 0)
        	{
            	break;
        	}
    	}




    	// Mandatos normales




    	jobs[currentJob].pids = (int *)malloc(line->ncommands * sizeof(int));
    	if (jobs[currentJob].pids == NULL)
    	{
        	fprintf(stderr, "Error: no se pudo reservar memoria");
        	exit(-1);
    	}
    	strcpy(jobs[currentJob].lineaTexto, buf);
    	jobs[currentJob].numCommands = line->ncommands;
    	// Comprobar de forma preventiva la existencia de los mandatos


	int fallo=0;
    	for (int i = 0; i < line->ncommands; i++)
    	{
        	if (access(line->commands[i].filename, F_OK) == -1)
        	{
            	fprintf(stderr, "Error: %s mandato no encontrado.\n", line->commands[i].argv[0]);
            	fallo++;
            	continue;
        	}
    	}
    	if(fallo){
     	fprintf(stderr, "No se ha ejecutado ningún comando.\n");
     	printf("msh > ");
     	continue;
    	}
   


    	// Los mandatos existen:
    	for (int i = 0; i < line->ncommands; i++)
    	{
        	if (i != (line->ncommands - 1))
        	{ // Solo crear pipes si hay mas de un comando
            	pipe(p);
        	}




        	pid = fork();
        	if (pid < 0)
        	{ /* Error */
            	fprintf(stderr, "Error: fallo en fork()");
            	exit(-1);
        	}
        	if (pid == 0)
        	{
            	if (line->background)
            	{
                	signal(SIGINT, SIG_IGN);
                	signal(SIGQUIT, SIG_IGN);
            	}




            	/// Entradas///
            	if (i == 0)
            	{ // Primer comando
                	if (line->redirect_input != NULL)
                	{ // redirigir la entrada
                    	int entrada;
                    	// printf("redirección de entrada: %s\n", line->redirect_input);
                    	entrada = open(line->redirect_input, O_RDONLY);
                    	if (entrada == -1)
                    	{
                        	fprintf(stderr, "Error: no se pudo leer de la entrada\n");
                    	}
                    	dup2(entrada, 0);
                	}
                	// Si no se redirige la entrada no se hace nada
            	}
            	else
            	{
                	dup2(entradaTemp, 0);
            	}




            	////Salidas/////
            	if (i == (line->ncommands - 1))
            	{ // Ultimo comando
                	if (line->redirect_output != NULL)
                	{ // Se redirige salida
                    	int salida;
                    	// printf("redirección de salida: %s\n", line->redirect_output);
                    	salida = open(line->redirect_output, O_WRONLY);
                    	if (salida == -1)
                    	{
                        	fprintf(stderr, "Error: no se pudo escribir en la salida\n");
                    	}
                    	dup2(salida, 1);
                	}
                	// Si no se redirige salida se queda como esta
            	}
            	else
            	{
                	close(p[0]);




                	dup2(p[1], 1);
            	}




            	////Errores///
            	// Todos los comandos
            	if (line->redirect_error != NULL)
            	{ // Se redirige error
                	int error;
                	// printf("redirección de errores: %s\n", line->redirect_error);
                	error = open(line->redirect_error, O_WRONLY);
                	if (error == -1)
                	{
                    	fprintf(stderr, "Error: no se pudo acceder al archivo de error\n");
                	}
                	dup2(error, 2);
            	}




            	execvp(line->commands[i].filename, line->commands[i].argv);
            	fprintf(stderr, "Error: algo salio mal\n");
        	}
        	else
        	{
            	if (i != (line->ncommands - 1))
            	{
                	close(p[1]);
            	}
            	if (i > 0)
            	{
                	close(entradaTemp);
            	}
            	// guardar el pid
            	jobs[currentJob].pids[i] = pid;
            	// cerrar entradaTemp, salidaTemp
            	entradaTemp = p[0];
            	// close(p[0]);
        	}
    	}
    	if (line->background) // Si eran mandatos para el background
    	{
        	printf("[%d] \t\t%s\n", currentJob, jobs[currentJob].lineaTexto);
        	jobsSize++; // Aumentar el array de jobs
        	jobs = (struct job *)realloc(jobs, jobsSize * sizeof(struct job));
        	if (jobs == NULL)
        	{
            	fprintf(stderr, "Error: no se pudo reservar memoria\n");
            	exit(-1);
        	}
        	else
        	{
            	currentJob = jobsSize - 1; // El current job siempre debe ser el ultimo elemento del array
        	}
    	}
    	else
    	{




        	for (int i = 0; i < line->ncommands; i++)
        	{                                                       	// Si esta en foreground se espera
            	pid_t result = waitpid(jobs[currentJob].pids[i], NULL, 0); // esperar al comando adecuado
            	if (result == -1)
            	{
                	fprintf(stderr, "Error: error en waitpid.\n");
                	exit(-1);
            	}
        	}
        	free(jobs[currentJob].pids); // se libera la lista de pids, la linea de texto se sobreescribirá para el siguiente comando
        	jobs[currentJob].pids = NULL;
    	}




    	currentJob = gestionarBackground();
    	printf("msh > ");
	}
	return 0;
}





















