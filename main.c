/*-
 * main.c
 * Minishell C source
 * Shows how to use "obtain_order" input interface function.
 *
 * Copyright (c) 1993-2002-2019, Francisco Rosales <frosal@fi.upm.es>
 * Todos los derechos reservados.
 *
 * Publicado bajo Licencia de Proyecto Educativo Práctico
 * <http://laurel.datsi.fi.upm.es/~ssoo/LICENCIA/LPEP>
 *
 * Queda prohibida la difusión total o parcial por cualquier
 * medio del material entregado al alumno para la realización
 * de este proyecto o de cualquier material derivado de este,
 * incluyendo la solución particular que desarrolle el alumno.
 *
 * DO NOT MODIFY ANYTHING OVER THIS LINE
 * THIS FILE IS TO BE MODIFIED
 */

#include <stddef.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <pwd.h>

extern int obtain_order(); /* See parser.y for description */

/**
 * Aplicamos redirecciones en funcion de los descriptores utilizados
 * @param filev --> array con los archivos utilizados en descriptores
 */
void redirecciones(char *filev[3])
{
	char *ent = filev[0];
	char *sal = filev[1];
	char *salerr = filev[2];
	int fd;
	if (ent != NULL)
	{
		fd = open(ent, O_RDONLY);
		if (fd == -1)
		{
			perror("Error con la redireccion de entrada");
			exit(EXIT_FAILURE);
		}
		dup2(fd, STDIN_FILENO);
		close(fd);
	}
	if (sal != NULL)
	{
		fd = open(sal, O_CREAT | O_TRUNC | O_WRONLY, 0666);
		if (fd == -1)
		{
			perror("Error con la redireccion de salida");
			exit(EXIT_FAILURE);
		}
		dup2(fd, STDOUT_FILENO);
		close(fd);
	}
	if (salerr != NULL)
	{
		fd = open(salerr, O_CREAT | O_TRUNC | O_WRONLY, 0666);
		if (fd == -1)
		{
			perror("Error con la redireccion de salida de error");
			exit(EXIT_FAILURE);
		}
		dup2(fd, STDERR_FILENO);
		close(fd);
	}
}

/**
 * PRECONDICIONES:
 * 1. opcion pertenece a {1,2,3}.
 * 2. El primer hueco de argumentos esta ocupado por el nombre del mandato
 * (cd, limit, umask).
 * Comprobamos la ejecucion de los mandatos internos, en funcion de los parametros
 * utilizados, ya que si no se ejecutan con los correspondientes, se lanza error.
 * Guia de mandatos:
 * 1--> cd
 * 2--> umask
 * 3--> limit
 * @param opcion --> opcion del programa
 * @param argumentos --> argumentos a comprobar
 * @return 0 si son correctos, -1 e.o.c
 */
int check_mandatosInternos(int opcion, char **argumentos)
{
	int expected_maxlenth_cd = 2, expected_maxlenth_umask = 2,
		expected_maxlenth_limit = 3, cont = 1;
	switch (opcion)
	{
	case 1:
		while (argumentos[cont] != NULL)
		{
			cont++;
		}
		if (cont <= expected_maxlenth_cd)
		{
			return 0;
		}
		else
		{
			return -1;
		}
		break;
	case 2:
		while (argumentos[cont] != NULL)
		{
			cont++;
		}
		if (cont <= expected_maxlenth_umask)
		{
			return 0;
		}
		else
		{
			return -1;
		}
		break;
	case 3:
		while (argumentos[cont] != NULL)
		{
			cont++;
		}
		if (cont <= expected_maxlenth_limit)
		{
			return 0;
		}
		else
		{
			return -1;
		}
		break;
	}

	return EXIT_SUCCESS;
}

/**
 * Ejecutamos el mandato interno cd
 * @param argumentos --> argumentos del programa.
 * @param filev --> posibles redirecciones.
 * @param tub --> flag para ver si esta en tuberia o no
 * (si no está en tuberia, aplicaremos redirecciones).
 * @return 0 si es exito, -1 e.o.c
 */
int execute_cd(char **argumentos, char **filev, int tub)
{
	if (check_mandatosInternos(1, argumentos) != -1)
	{
		/**
		 * Para las redirecciones haremos una copia de los descriptores, ya que
		 * los mandatos internos manejan estos descriptores de una forma diferente
		 * a los mandatos normales
		 */

		int copy_stdin = dup(STDIN_FILENO);
		int copy_stdout = dup(STDOUT_FILENO);
		int copy_stderr = dup(STDERR_FILENO);

		if (!tub)
		{
			redirecciones(filev);
		}

		/* Caso de mandato cd sin ruta --> cambiamos al directorio HOME asociado a la variable de entorno propia */
		if (argumentos[1] == NULL)
		{
			char *home = getenv("HOME");
			if (home != NULL)
			{
				if (chdir(home) != 0)
				{
					perror("Error al cambiar al directorio especificado en HOME");
					return -1;
				}
			}
		}
		else
		{
			/* Caso de mandato cd con ruta --> cambiamos al directorio indicado */
			if (chdir(argumentos[1]) != 0)
			{
				perror("Error al cambiar de directorio");
				return -1;
			}
		}

		/* Finalmente, imprimimos el directorio */

		char dir[750];
		if (getcwd(dir, sizeof(dir)) != NULL)
		{
			printf("%s\n", dir);
		}
		else
		{
			perror("Error al obtener el directorio actual");
			return -1;
		}

		/**
		 * Restauramos ahora todo a la nromalidad como siempre...
		 */

		if (!tub)
		{
			dup2(copy_stdin, STDIN_FILENO);
			dup2(copy_stdout, STDOUT_FILENO);
			dup2(copy_stderr, STDERR_FILENO);
		}
		close(copy_stdin);
		close(copy_stdout);
		close(copy_stderr);

		return EXIT_SUCCESS;
	}
	else
	{
		perror("Parametros incorrectos para cd. Uso de cd: cd [Directorio]");
		return -1;
	}
}

/**
 * Ejecutamos el mandato interno umask
 * @param argumentos --> argumentos del programa.
 * @param filev --> posibles redirecciones.
 * @param tub --> flag para ver si esta en tuberia o no
 * (si no está en tuberia, aplicaremos redirecciones).
 * @return 0 si es exito, -1 e.o.c
 */
int execute_umask(char **argumentos, char **filev, int tub)
{

	if (check_mandatosInternos(2, argumentos) != -1)
	{
		int i;
		mode_t prev_mask, new_mask;

		/**
		 * Para las redirecciones haremos una copia de los descriptores, ya que
		 * los mandatos internos manejan estos descriptores de una forma diferente
		 * a los mandatos normales
		 */

		int copy_stdin = dup(STDIN_FILENO);
		int copy_stdout = dup(STDOUT_FILENO);
		int copy_stderr = dup(STDERR_FILENO);

		if (!tub)
		{
			redirecciones(filev);
		}

		if (argumentos[1] != NULL)
		{

			/**
			 * Primero comprobamos si la máscara
			 * está en el rango adecuado comprobando los caracteres de
			 * argumentos[1] y que la longitud de este array no es mayor de 3.
			 */

			char *argv = argumentos[1];

			for (i = 0; argv[i] != '\0'; i++)
			{
				char c = argv[i];
				if (c > '7' || c < '0' || strlen(argv) > 3)
				{
					perror("Numero incorrecto o fuera del rango posible");
					return -1;
				}
			}
			/**
			 * Si no ha habido problemas,
			 * asignamos la nueva mascara extrayendo el numero con strol
			 * y la imprimimos por pantalla.
			 */
			new_mask = (mode_t)strtol(argumentos[1], NULL, 8);
			umask(new_mask);
			printf("%o\n", new_mask);
		}
		else
		{
			/**
			 * Almacenamos el valor de la antigua mascara en una variable, para luego
			 * restaurarla y conseguir que se imprima correctamente.
			 */
			prev_mask = umask(-1);
			umask(prev_mask);
			printf("%o\n", prev_mask);
		}

		/**
		 * Restauramos ahora todo a la normalidad como siempre...
		 */

		if (!tub)
		{
			dup2(copy_stdin, STDIN_FILENO);
			dup2(copy_stdout, STDOUT_FILENO);
			dup2(copy_stderr, STDERR_FILENO);
		}
		close(copy_stdin);
		close(copy_stdout);
		close(copy_stderr);

		return EXIT_SUCCESS;
	}
	else
	{
		perror("Parametros incorrectos para umask. Uso de umask: umask [Valor]");
		return -1;
	}
}

/**
 * Obtenemos el recurso en funcion del argumento
 * @param argumentos --> argumentos especificados
 * @param nombre_recurso --> nombre del recurso
 * @return el indice del recurso, -1 en otro caso.
 */
int get_recurso(char **argumentos)
{
	if (strcmp(argumentos[1], "cpu") == 0)
	{
		return RLIMIT_CPU;
	}
	else if (strcmp(argumentos[1], "fsize") == 0)
	{
		return RLIMIT_FSIZE;
	}
	else if (strcmp(argumentos[1], "data") == 0)
	{
		return RLIMIT_DATA;
	}
	else if (strcmp(argumentos[1], "stack") == 0)
	{
		return RLIMIT_STACK;
	}
	else if (strcmp(argumentos[1], "core") == 0)
	{
		return RLIMIT_CORE;
	}
	else if (strcmp(argumentos[1], "nofile") == 0)
	{
		return RLIMIT_NOFILE;
	}
	else
	{
		return -1;
	}
}

/**
 * Ejecutamos el mandato interno limit
 * @param argumentos --> argumentos del programa.
 * @param filev --> posibles redirecciones.
 * @param tub --> flag para ver si esta en tuberia o no
 * (si no está en tuberia, aplicaremos redirecciones).
 * @return 0 si es exito, -1 e.o.c
 */
int execute_limit(char **argumentos, char **filev, int tub)
{

	int resource;
	struct rlimit limit;

	if (check_mandatosInternos(3, argumentos) != -1)
	{
		/**
		 * Para las redirecciones haremos una copia de los descriptores, ya que
		 * los mandatos internos manejan estos descriptores de una forma diferente
		 * a los mandatos normales
		 */

		int copy_stdin = dup(STDIN_FILENO);
		int copy_stdout = dup(STDOUT_FILENO);
		int copy_stderr = dup(STDERR_FILENO);

		if (!tub)
		{
			redirecciones(filev);
		}

		if (argumentos[1] != NULL)
		{
			if (argumentos[2] != NULL)
			{
				/**
				 * Obtenemos el recurso en funcion del mandato
				 * correspondiente.
				 */
				resource = get_recurso(argumentos);
				if (resource == -1)
				{
					perror("Recurso desconocido");
					return -1;
				}

				limit.rlim_cur = atoi(argumentos[2]);
				limit.rlim_max = limit.rlim_cur;

				if (setrlimit(resource, &limit) == -1)
				{
					perror("Error al establecer el límite");
					return -1;
				}
			}
			else
			{
				resource = get_recurso(argumentos);
				if (resource == -1)
				{
					perror("Recurso desconocido");
					return -1;
				}
				getrlimit(resource, &limit);
				printf("%s\t%d\n", argumentos[1], (int)limit.rlim_cur);
			}
		}
		else
		{

			/**
			 * Imprimimos todos los limites corrientes
			 */

			getrlimit(RLIMIT_CPU, &limit);
			printf("%s\t%d\n", "cpu", (int)limit.rlim_cur);

			getrlimit(RLIMIT_FSIZE, &limit);
			printf("%s\t%d\n", "fsize", (int)limit.rlim_cur);

			getrlimit(RLIMIT_DATA, &limit);
			printf("%s\t%d\n", "data", (int)limit.rlim_cur);

			getrlimit(RLIMIT_STACK, &limit);
			printf("%s\t%d\n", "stack", (int)limit.rlim_cur);

			getrlimit(RLIMIT_CORE, &limit);
			printf("%s\t%d\n", "core", (int)limit.rlim_cur);

			getrlimit(RLIMIT_NOFILE, &limit);
			printf("%s\t%d\n", "nofile", (int)limit.rlim_cur);
		}

		/**
		 * Restauramos ahora todo a la normalidad como siempre...
		 */

		if (!tub)
		{
			dup2(copy_stdin, STDIN_FILENO);
			dup2(copy_stdout, STDOUT_FILENO);
			dup2(copy_stderr, STDERR_FILENO);
		}
		close(copy_stdin);
		close(copy_stdout);
		close(copy_stderr);

		return EXIT_SUCCESS;
	}
	else
	{
		perror("Parametros incorrectos para limit. Uso de limit: limit [Recurso [Máximo]]\n");
		return -1;
	}
}

/**
 * Ejecutamos el mandato interno set
 * @param argumentos --> argumentos del programa.
 * @param filev --> posibles redirecciones.
 * @param tub --> flag para ver si esta en tuberia o no
 * (si no está en tuberia, aplicaremos redirecciones).
 * @return 0 si es exito, -1 e.o.c
 */
int execute_set(char **argumentos, char **filev, int tub)
{
	int i;
	extern char **environ;
	char *var_name, *var_value;
	/**
	 * Para las redirecciones haremos una copia de los descriptores, ya que
	 * los mandatos internos manejan estos descriptores de una forma diferente
	 * a los mandatos normales
	 */
	int copy_stdin = dup(STDIN_FILENO);
	int copy_stdout = dup(STDOUT_FILENO);
	int copy_stderr = dup(STDERR_FILENO);

	if (!tub)
	{
		redirecciones(filev);
	}

	if (argumentos[1] != NULL)
	{
		var_name = argumentos[1];
		if (argumentos[2] != NULL)
		{
			/* Inicializamos la variable como vacia*/
			var_value = (char *)calloc(1, sizeof(char));
			/* Iremos recorreidno el array de argumentos concatenando las palabras
			que aparezcan de argumentos ...*/
			for (int i = 2; argumentos[i] != NULL; i++)
			{
				/* IMPORTANTE: nos aseguramos de que haya espacio suficienta para cada variable con realloc*/
				var_value = (char *)realloc(var_value, strlen(var_value) + strlen(argumentos[i]) + 2);
				/* Concatenamos con argumento y un espacio en blanco */
				strcat(var_value, argumentos[i]);
				strcat(var_value, " ");
			}

			/* Eliminamos el espacio en blanco ...*/
			if (strlen(var_value) > 0)
			{
				var_value[strlen(var_value) - 1] = '\0';
			}

			/*Comprobamos si existe una variable con ese nombre; si existe
			lo reemplazamos, sino la metemos en las variables de entorno.*/

			char *existing_value = getenv(var_name);
			if (existing_value != NULL)
			{
				/* Creamos la nueva variable, escribimos el contenido
				de var_value (el contenido de la nueva variabl) en la variable
				especifica, la seteamos en variables de entorno y liberamos
				su memoria.*/

				char *new_value = (char *)calloc(strlen(existing_value) + strlen(var_value) + 2, sizeof(char));
				sprintf(new_value, "%s", var_value);
				setenv(var_name, new_value, 1);
				free(new_value);
			}
			else
			{
				/* Simplemente la establecemos reescribiendola */
				setenv(var_name, var_value, 1);
			}
			/*Imprimimos el valor y liberamos toda la memoria asignada */
			printf("%s=%s\n", var_name, var_value);
			free(var_value);
		}
		else
		{
			/**
			 * Imprimimos la variable de entorno correspondiente con
			 * el formato especificado si y solo si existe, si no, se
			 * notifica un error mostrando que no existe.
			 */
			var_value = getenv(var_name);
			if (var_value != NULL)
			{
				printf("%s=%s\n", var_name, var_value);
			}
			else
			{
				perror("Variable de entorno no definida");
				return -1;
			}
		}
	}
	else
	{
		/**
		 * Imprimimos todas las variables de entorno que tenemos
		 * registradas.
		 */
		for (i = 0; environ[i] != NULL; i++)
		{
			printf("%s\n", environ[i]);
		}
	}

	/**
	 * Restauramos ahora todo a la normalidad como siempre...
	 */

	if (!tub)
	{
		dup2(copy_stdin, STDIN_FILENO);
		dup2(copy_stdout, STDOUT_FILENO);
		dup2(copy_stderr, STDERR_FILENO);
	}
	close(copy_stdin);
	close(copy_stdout);
	close(copy_stderr);

	return EXIT_SUCCESS;
}

/**
 * Manejamos los metacaracteres segun se explica en la practica
 * @param argv --> argumento en cuestion a expandir
 * @return la nueva cadena sin el metacaracter y con el valor sustituido
 * correctamente, el texto original e.o.c
 */
char *expand_metacaracteres(char *argv)
{
	char *nueva_cadena = NULL;
	char *cop_texto = argv;
	char *curva = strchr(argv, '~');
	char *dolar = strchr(argv, '$');

	if (curva != NULL)
	{
		char *usuario = curva + 1;
		/* Vemos si el usuario contiene el formato correcto...*/
		if (sscanf(usuario, "%[_a-zA-Z0-9]", usuario) == 1)
		{
			/* Obtenemos de la estructura el directorio del usuario
			(si existe)*/

			struct passwd *pw = getpwnam(usuario);
			if (pw != NULL)
			{
				/* Asignamos la memoria correspondiente y "creamos la cadena expandida" */
				nueva_cadena = realloc(nueva_cadena, strlen(argv) + strlen(pw->pw_dir) + 1);
				strcpy(nueva_cadena, pw->pw_dir);
				strcat(nueva_cadena, usuario + strlen(usuario));
			}
		}
		else
		{
			/* Si no, se imprime el directoro home del usuario actual */

			char *home_dir = getenv("HOME");
			nueva_cadena = realloc(nueva_cadena, strlen(argv) + strlen(home_dir) + 1);
			strcpy(nueva_cadena, home_dir);
			strcat(nueva_cadena, usuario);
		}
	}

	if (dolar != NULL)
	{
		/* Se asume que nombres de variables de entorno son < 500 ...*/

		char variable[500];
		/* Comprobamos si el formato de la variable es el correcto... */
		if (sscanf(dolar + 1, "%[_a-zA-Z0-9]", variable) == 1)
		{
			/* Obtenemos finalmente esa variable */

			char *env_var = getenv(variable);
			if (env_var != NULL)
			{
				char *cadena_anterior = strndup(argv, dolar - argv);
				/* Asignamos la memoria correspondiente y "creamos la cadena expandida" */
				nueva_cadena = realloc(nueva_cadena, strlen(cadena_anterior) + strlen(env_var) +
														 strlen(dolar + 1 + strlen(variable)) + 1);
				strcpy(nueva_cadena, cadena_anterior);
				strcat(nueva_cadena, env_var);
				strcat(nueva_cadena, dolar + 1 + strlen(variable));
				/* Liberamos la memoria ...*/
				free(cadena_anterior);
			}
		}
	}

	return (nueva_cadena != NULL) ? nueva_cadena : cop_texto;
}

int main(void)
{
	/** La linea de comando*/
	char ***argvv = NULL;
	/** El mandato específico con sus argumentos*/
	char **argv = NULL;
	/** @param filev --> Los archivos que se utilizan como redirección
	 * @param prompt --> PRIMERA VARIABLE ESPECIAL, representa
	 * el mensaje de apremio antes de leer cada lı́nea.
	 * @param pid_msh --> pid del minishell
	 * @param pid_bg --> pid del ultimo proceso en bg
	 * @param status_valor --> valor de terminacion del último mandato o
	 * pipeline ejecutado en foreground.
	 */
	char *filev[3] = {NULL, NULL, NULL}, *prompt = "msh> ", pid_msh[15],
		 pid_bg[15], status_valor[15];
	/** @param bg --> ver si esta en background
	 * @param status --> valor de finalizacion de los hijos
	 * @param ret --> resultado de obtain order (ver abajo posibles valores)
	 * @param i --> contador para redirecciones o lo que se necesite
	 * @param argvc --> numero de mandatos (> 1 si hay pipes)
	 * @param prevfd --> tuberia anterior
	 * @param actfd --> tuberia actual
	 * @param bg_subshell --> ver si esta en background un mandato interno
	 */
	int bg, status, ret, i, argvc, prevfd[2], actfd[2], bg_subshell;
	/** @param pid_child --> pid de los hijos
	 * @param bgpid --> pid de los mandatos en background
	 * @param pid_subshell --> pid del posible subshell que se crea
	 * si hay background en mandatos internos / los mandatos
	 * internos no son los ultimos en la secuencia.
	 * @param pid_minishell --> pid del proceso principal minishell
	 * (SEGUNDA VARIABLE ESPECIAL)
	 */
	pid_t pid_child, bgpid, pid_subshell, pid_minishell = getpid();

	setbuf(stdout, NULL); /* Unbuffered */
	setbuf(stdin, NULL);

	/* Hacemos que el minishell ignore las señales... */

	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	/* Establecemos la primera variable especial */
	setenv("prompt", prompt, 1);

	/* Establecemos la segunda variable especial */
	snprintf(pid_msh, sizeof(pid_msh), "%d", pid_minishell);
	setenv("mypid", pid_msh, 1);

	while (1)
	{
		fprintf(stderr, "%s", "msh> "); /* Prompt */
		ret = obtain_order(&argvv, filev, &bg);
		if (ret == 0)
		{
			break; /* EOF */
		}
		if (ret == -1)
		{
			continue; /* Syntax error */
		}
		argvc = ret - 1; /* Line */
		if (argvc == 0)
		{
			continue; /* Empty line */
		}

		/**
		 * Manejamos el uso de metacaracteres
		 */
		for (i = 0; argvv[i] != NULL; i++)
		{
			for (int j = 0; argvv[i][j] != NULL; j++)
			{
				argvv[i][j] = expand_metacaracteres(argvv[i][j]);
			}
		}

		/* Si solo tenemos un mandato... */
		if (argvc < 2)
		{
			bg_subshell = 0;
			argv = argvv[0];

			if (strcmp(argv[0], "cd") == 0)
			{
				/*Si el mandato interno esta en background,
				ejecutamos en un subshell este mandato e imprimimos
				su pid*/
				if (bg)
				{
					bg_subshell = 1;
					pid_subshell = fork();
					switch (pid_subshell)
					{
					case -1:
						perror("Hijo (subshell) creado incorrectamente");
						exit(EXIT_FAILURE);
						break;

					case 0:
						execute_cd(argv, filev, 0);
						exit(EXIT_SUCCESS);
						break;

					default:
						bgpid = pid_subshell;
						fprintf(stderr, "[%d]\n", bgpid);
						/* Establecemos la tercera variable especial*/
						snprintf(pid_bg, sizeof(pid_bg), "%d", bgpid);
						setenv("bgpid", pid_bg, 1);
						break;
					}
				}
				else
				{
					/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
					if (!execute_cd(argv, filev, 0))
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 0);
						setenv("status", status_valor, 1);
					}
					else
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 1);
						setenv("status", status_valor, 1);
					}
				}
			}
			else if (strcmp(argv[0], "umask") == 0)
			{
				/*Si el mandato interno esta en background,
				ejecutamos en un subshell este mandato e imprimimos
				su pid*/
				if (bg)
				{
					bg_subshell = 1;
					pid_subshell = fork();
					switch (pid_subshell)
					{
					case -1:
						perror("Hijo (subshell) creado incorrectamente");
						exit(EXIT_FAILURE);
						break;

					case 0:
						execute_umask(argv, filev, 0);
						exit(EXIT_SUCCESS);
						break;

					default:
						bgpid = pid_subshell;
						fprintf(stderr, "[%d]\n", bgpid);
						/* Establecemos la tercera variable especial*/
						snprintf(pid_bg, sizeof(pid_bg), "%d", bgpid);
						setenv("bgpid", pid_bg, 1);
						break;
					}
				}
				else
				{
					/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
					if (!execute_umask(argv, filev, 0))
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 0);
						setenv("status", status_valor, 1);
					}
					else
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 1);
						setenv("status", status_valor, 1);
					}
				}
			}
			else if (strcmp(argv[0], "limit") == 0)
			{
				/*Si el mandato interno esta en background,
				ejecutamos en un subshell este mandato e imprimimos
				su pid*/
				if (bg)
				{
					bg_subshell = 1;
					pid_subshell = fork();
					switch (pid_subshell)
					{
					case -1:
						perror("Hijo (subshell) creado incorrectamente");
						exit(EXIT_FAILURE);
						break;

					case 0:
						execute_limit(argv, filev, 0);
						exit(EXIT_SUCCESS);
						break;

					default:
						bgpid = pid_subshell;
						fprintf(stderr, "[%d]\n", bgpid);
						/* Establecemos la tercera variable especial*/
						snprintf(pid_bg, sizeof(pid_bg), "%d", bgpid);
						setenv("bgpid", pid_bg, 1);
						break;
					}
				}
				else
				{
					/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
					if (!execute_limit(argv, filev, 0))
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 0);
						setenv("status", status_valor, 1);
					}
					else
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 1);
						setenv("status", status_valor, 1);
					}
				}
			}
			else if (strcmp(argv[0], "set") == 0)
			{
				/*Si el mandato interno esta en background,
				ejecutamos en un subshell este mandato e imprimimos
				su pid*/
				if (bg)
				{
					bg_subshell = 1;
					pid_subshell = fork();
					switch (pid_subshell)
					{
					case -1:
						perror("Hijo (subshell) creado incorrectamente");
						exit(EXIT_FAILURE);
						break;

					case 0:
						execute_set(argv, filev, 0);
						exit(EXIT_SUCCESS);
						break;

					default:
						bgpid = pid_subshell;
						fprintf(stderr, "[%d]\n", bgpid);
						/* Establecemos la tercera variable especial*/
						snprintf(pid_bg, sizeof(pid_bg), "%d", bgpid);
						setenv("bgpid", pid_bg, 1);
						break;
					}
				}
				else
				{
					/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
					if (!execute_set(argv, filev, 0))
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 0);
						setenv("status", status_valor, 1);
					}
					else
					{
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", 1);
						setenv("status", status_valor, 1);
					}
				}
			}
			else
			{
				pid_child = fork();
				switch (pid_child)
				{
				case -1:
					perror("Hijo creado incorrectamente");
					exit(EXIT_FAILURE);
					break;

				case 0:
					/* Si los mandatos estan en backgournd, establecemos que no
					se mueran por la señales; si no, hacemos que se mueran. */
					if (!bg)
					{
						signal(SIGINT, SIG_DFL);
						signal(SIGQUIT, SIG_DFL);
					}
					else
					{
						signal(SIGINT, SIG_IGN);
						signal(SIGQUIT, SIG_IGN);
					}

					/*
					Manejamos las redirecciones en la rama del hijo
					*/
					redirecciones(filev);
					execvp(argv[0], argv);
					perror("Mandato ejecutado incorrectamente");
					exit(EXIT_FAILURE);
					break;

				default:
					/* Si el proceso no está en segundo plano, hacemos que espere.*/
					if (!bg)
					{

						waitpid(pid_child, &status, 0);
						/* Establecemos la cuarta variable especial*/
						snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
						setenv("status", status_valor, 1);
					}
					else if (!bg_subshell)

					{
						/* Si el proceso se ejecuta en segundo plano,
						actualizamos bgpid y se muestra el mensaje. */
						bgpid = pid_child;
						fprintf(stderr, "[%d]\n", bgpid);
						/* Establecemos la tercera variable especial*/
						snprintf(pid_bg, sizeof(pid_bg), "%d", bgpid);
						setenv("bgpid", pid_bg, 1);
					}

					break;
				}
			}
		}
		else if (argvc >= 2)
		{
			/* Manejo de tuberías (argvc >= 2)*/

			/** Array para almacenar los hijos de las tuberias
			 * (en funcion del numero de argumentos que tenemos)
			 */
			pid_t pid_children[argvc];

			for (i = 0; i < argvc; i++)
			{
				argv = argvv[i];
				/* Solo creamos tuberias
				antes de llegar al ultimo mandato*/

				if (i < argvc - 1)
				{
					if (pipe(actfd) == -1)
					{
						perror("Error al crear la tubería");
						exit(EXIT_FAILURE);
					}
				}

				pid_children[i] = fork();
				switch (pid_children[i])
				{
				case -1:
					perror("Hijo creado incorrectamente");
					exit(EXIT_FAILURE);
					break;

				case 0:

					if (i == 0)
					{
						/*Redirigimos la entrada del primer mandato */
						if (filev[0] != NULL)
						{
							int fd = open(filev[0], O_RDONLY);
							if (fd == -1)
							{
								perror("Error con la redireccion de entrada");
								exit(EXIT_FAILURE);
							}
							dup2(fd, STDIN_FILENO);
							close(fd);
						}
					}
					else if (i == argvc - 1)
					{
						/* Regirimos la salida del ultimo mandato */
						if (filev[1] != NULL)
						{
							int fd = open(filev[1], O_CREAT | O_TRUNC | O_WRONLY, 0666);
							if (fd == -1)
							{
								perror("Error con la redireccion de salida");
								exit(EXIT_FAILURE);
							}
							dup2(fd, STDOUT_FILENO);
							close(fd);
						}
					}
					/* Se mete solo aquí si
					es el último mandato*/
					if (i > 0)
					{

						dup2(prevfd[0], STDIN_FILENO);
						close(prevfd[1]);
						close(prevfd[0]);
					}
					/* Se mete solo aquí si
					es el primer mandato*/
					if (i < argvc - 1)
					{

						dup2(actfd[1], STDOUT_FILENO);
						close(actfd[1]);
						close(actfd[0]);
					}

					if (strcmp(argv[0], "cd") == 0)
					{
						if (i < argvc - 1)
						{
							pid_subshell = fork();
							switch (pid_subshell)
							{
							case -1:
								perror("Hijo (subshell) creado incorrectamente");
								exit(EXIT_FAILURE);
								break;

							case 0:
								execute_cd(argv, filev, 1);
								break;

							default:
								waitpid(pid_subshell, &status, 0);
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
								setenv("status", status_valor, 1);
								break;
							}
						}
						else
						{
							/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
							if (!execute_cd(argv, filev, 0))
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 0);
								setenv("status", status_valor, 1);
							}
							else
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 1);
								setenv("status", status_valor, 1);
							}
						}
						exit(EXIT_SUCCESS);
					}
					else if (strcmp(argv[0], "umask") == 0)
					{
						if (i < argvc - 1)
						{
							pid_subshell = fork();
							switch (pid_subshell)
							{
							case -1:
								perror("Hijo (subshell) creado incorrectamente");
								exit(EXIT_FAILURE);
								break;

							case 0:
								execute_umask(argv, filev, 1);
								break;

							default:
								waitpid(pid_subshell, &status, 0);
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
								setenv("status", status_valor, 1);
								break;
							}
						}
						else
						{
							/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
							if (!execute_umask(argv, filev, 0))
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 0);
								setenv("status", status_valor, 1);
							}
							else
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 1);
								setenv("status", status_valor, 1);
							}
						}
						exit(EXIT_SUCCESS);
					}
					else if (strcmp(argv[0], "limit") == 0)
					{
						if (i < argvc - 1)
						{
							pid_subshell = fork();
							switch (pid_subshell)
							{
							case -1:
								perror("Hijo (subshell) creado incorrectamente");
								exit(EXIT_FAILURE);
								break;

							case 0:
								execute_limit(argv, filev, 1);
								break;

							default:
								waitpid(pid_subshell, &status, 0);
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
								setenv("status", status_valor, 1);
								break;
							}
						}
						else
						{
							/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
							if (!execute_limit(argv, filev, 0))
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 0);
								setenv("status", status_valor, 1);
							}
							else
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 1);
								setenv("status", status_valor, 1);
							}
						}
						exit(EXIT_SUCCESS);
					}
					else if (strcmp(argv[0], "set") == 0)
					{
						if (i < argvc - 1)
						{
							pid_subshell = fork();
							switch (pid_subshell)
							{
							case -1:
								perror("Hijo (subshell) creado incorrectamente");
								exit(EXIT_FAILURE);
								break;

							case 0:
								execute_set(argv, filev, 1);
								break;

							default:
								waitpid(pid_subshell, &status, 0);
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
								setenv("status", status_valor, 1);
								break;
							}
						}
						else
						{
							/* Con mandatos internos se pone un 0 si se ha ejecutado
					correctamente y != 0 si no es correcto */
							if (!execute_set(argv, filev, 0))
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 0);
								setenv("status", status_valor, 1);
							}
							else
							{
								/* Establecemos la cuarta variable especial*/
								snprintf(status_valor, sizeof(status_valor), "%d", 1);
								setenv("status", status_valor, 1);
							}
						}
						exit(EXIT_SUCCESS);
					}
					else
					{
						/* Se mete en ambos si estamos
						en madatos del medio*/
						execvp(argv[0], argv);
						perror("Mandato ejecutado incorrectamente");
						exit(EXIT_FAILURE);
					}

					break;

				default:

					/* Se mete solo aquí si
					es el último mandato*/

					if (i > 0)
					{
						/* El padre cierra las tuberias anteriores...*/

						close(prevfd[0]);
						close(prevfd[1]);
					}

					/* Se mete solo aquí si
					es el primer mandato*/

					if (i < argvc - 1)
					{
						/* La tuberia anterior se convierte en la actual*/

						prevfd[0] = actfd[0];
						prevfd[1] = actfd[1];
					}

					/* Se mete en ambos si estamos
					en madatos del medio*/
					break;
				}
			}

			/* ... y las actuales */
			close(actfd[0]);
			close(actfd[1]);

			/* Hacemos que se espere por el ultimo mandato en ejecucion. */

			waitpid(pid_children[argvc - 1], &status, 0);
			/* Establecemos la cuarta variable especial*/
			snprintf(status_valor, sizeof(status_valor), "%d", WEXITSTATUS(status));
			setenv("status", status_valor, 1);
		}
	}

	exit(EXIT_SUCCESS);
	return 0;
}
