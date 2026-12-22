#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/*
#define K_MAX_INT_X10   429496730UL
#define K_MAX_INT_ADD9 4294967286UL
//renvoie 1 si str1 est avant str2, avec prise en compte des nombres dans les chaines
int strcmp_n(const char* par_str1, const char* par_str2)
{
	int ret = 0; //<=> identique
	bool cont = true;
	char *pstr1 = (char*)par_str1;
	char *pstr2 = (char*)par_str2;

	int pos1 = 0;
	int pos2 = 0;
	unsigned long num1;
	unsigned long num2;
	char curDigit;

	while(cont)
	{
		//avancer tant que les caractères sont identiques
 		while(*pstr1 == *pstr2 && *pstr1 != '\0' && *pstr2 != '\0')
		{
			pstr1++;
			pstr2++;
			pos1++;
			pos2++;
		}

 		if(*pstr1 == *pstr2 && *pstr1 == '\0') //à la fin des deux chaines
 		{
 			ret = 0;
 			cont = false;
 		}
 		else if(*pstr1 == '\0') //à la fin de la premiere chaine
 		{
 			ret = -1;
 			cont = false;
 		}
 		else if(*pstr2 == '\0') //à la fin de la seconde chaine
 		{
 			ret = 1;
 			cont = false;
 		}
 		else //pas à la fin mais caractères différents
 		{
 			bool isNnum1 = *pstr1 <= '9' && *pstr1 >= '0';
 			bool isNnum2 = *pstr2 <= '9' && *pstr2 >= '0';
 			if(!isNnum1 || !isNnum2) //l'un des 2 caractères différents n'est pas un chiffre
 			{
 				ret = *pstr1 < *pstr2 ? -1 : 1;
 				cont = false;
 			}
 			else //les 2 sont des chiffres
 			{
 				char *pstart1 = pstr1;
 				char *pstart2 = pstr2;
 				int nNums1 = 0;
 				int nNums2 = 0;

 				//recherche de la valeur du nombre de la chaine 1
 				num1 = 0;
 				curDigit = 0;
 				bool overflow1 = false;
 				while(*pstr1 >= '0' && *pstr1 <= '9')
 				{
 					if(!overflow1)
 					{
 						curDigit = (*pstr1 - '0');

 						if(num1 > K_MAX_INT_X10) //on sait que cette valeur *10 abouti à un overflow
 						{
 							overflow1 = true;
 						}
 						num1 = num1 * 10;

 						if(num1 > K_MAX_INT_ADD9) //on sait que cette valeur + 9 + 1 abouti à un overflow
 						{
 							overflow1 = true;
 						}
 	 					num1 += curDigit;
 					}
	 				nNums1++;

	 				pstr1++;
 				}

 				//recherche de la valeur du nombre de la chaine 21
 				num2 = 0;
 				bool overflow2 = false;
 				while(*pstr2 >= '0' && *pstr2 <= '9')
 				{
 					if(!overflow2)
					{
						curDigit = (*pstr2 - '0');

						if(num2 > K_MAX_INT_X10) //on sait que cette valeur *10 abouti � un overflow
						{
							overflow2 = true;
						}
						num2 = num2 * 10;

						if(num2 > K_MAX_INT_ADD9) //on sait que cette valeur + 9 + 1 abouti � un overflow
						{
							overflow2 = true;
						}
	 					num2 += curDigit;
					}
 					nNums2++;

 					pstr2++;
 				}

 				if(!overflow1 && !overflow2) //si pas d'overflow
 				{
 					if(num1 == num2)
 					{
 						 if(*pstr1 == '\0' && *pstr1 == '\0') //on est � la fin des 2 chaines
 						 {
 							 ret = 0;
 							 cont = false;
 						 }
 					}
 					else
 					{
 						ret = num1 < num2 ? -1 : 1;
 						cont = false;
 					}
 				}
 				else //un overflow sur un des deux ou les 2
 				{
 					cont = false;
 					if(overflow1 && overflow2) //overflow sur les 2 => on force l'arret
 					{
 						if(nNums1 != nNums2)
						{
 							ret = nNums1 < nNums2 ? -1 : 1;
						}
 						else //les nombres dans les chaines font la m�me longueur
 						{
 							ret = 1;
 							if(*pstart1 == *pstart2)
 							{
 								ret = 0;
 							}
 							else if(*pstart1 < *pstart2)
 							{
 								ret = -1;
 							}
 						}
 					}
 					else if(overflow1) //le premier � fait un overflow et pas le second : le premier est apres
 					{
 						ret = 1;
 					}
 					else
 					{
 						ret = -1;
 					}
 				}
 			}
 		}
	}

	return ret;
}*/


//renvoie 1 si str1 est avant str2, avec prise en compte des nombres dans les chaines
int strcmp_n(const char* par_str1, const char* par_str2)
{
	int ret = 0; //<=> identique
	bool cont = true;
	char *pstr1 = (char*)par_str1;
	char *pstr2 = (char*)par_str2;

	int pos1 = 0;
	int pos2 = 0;

	while(cont)
	{
		//avancer tant que les caractères sont identiques
 		while(*pstr1 == *pstr2 && *pstr1 != '\0' && *pstr2 != '\0')
		{
			pstr1++;
			pstr2++;
			pos1++;
			pos2++;
		}

 		if(*pstr1 == *pstr2 && *pstr1 == '\0') //à la fin des deux chaines
 		{
 			ret = 0;
 			cont = false;
 		}
 		else if(*pstr1 == '\0') //à la fin de la premiere chaine
 		{
 			ret = -1;
 			cont = false;
 		}
 		else if(*pstr2 == '\0') //à la fin de la seconde chaine
 		{
 			ret = 1;
 			cont = false;
 		}
 		else //pas à la fin mais caractères différents
 		{
 			bool isNnum1 = *pstr1 <= '9' && *pstr1 >= '0';
 			bool isNnum2 = *pstr2 <= '9' && *pstr2 >= '0';
 			if(!isNnum1 || !isNnum2) //l'un des 2 caractères différents n'est pas un chiffre
 			{
 				ret = *pstr1 < *pstr2 ? -1 : 1;
 				cont = false;
 			}
 			else //les 2 sont des chiffres
 			{
 				//si on n'est pas dans un nombre
 				if(pstr1 > par_str1 && *(pstr1-1) < '0' && *(pstr1-1) > '9')
 				{
					//passer les premiers 0
					while(*pstr1 == '0' && *pstr1 != '\0')
					{
						pstr1++;
					}
 				}
 				//si on n'est pas dans un nombre
 				if(pstr2 > par_str2 && *(pstr2-1) < '0' && *(pstr2-1) > '9')
 				{
					while(*pstr2 == '0' && *pstr2 != '\0')
					{
						pstr2++;
					}
 				}

 				//si les 2 sont encore des chiffres
 	 			isNnum1 = *pstr1 <= '9' && *pstr1 >= '0';
 	 			isNnum2 = *pstr2 <= '9' && *pstr2 >= '0';
 				if(isNnum1 && isNnum2)
 				{
					//        s--v
					//1 : abv09558x
					//2 : abv0765er
	 				//        s-^
 	 				char *pstart1 = pstr1;
 	 				char *pstart2 = pstr2;
 	 				//passer tous les chiffres
 	 				while(*pstr1 >= '0' && *pstr1 <= '9' && *pstr1 != '\0') pstr1++;
 	 				while(*pstr2 >= '0' && *pstr2 <= '9' && *pstr2 != '\0') pstr2++;

 	 				//passer les chiffres identiques
 	 				while(*pstart1 == *pstart2 && pstart1 != pstr1 && pstart2 != pstr2)
 	 				{
 	 					pstart1++;
 	 					pstart2++;
 	 				}


					//        v
					//1 : abv098x
					//2 : abv07er
	 				//        ^
 	 				//comparaison de la taille des nombres
 	 				int n1 = pstr1 - pstart1;
 	 				int n2 = pstr2 - pstart2;
 	 				if(n1 > n2)
 	 				{
 	 					ret = 1;
 	 					cont = false;
 	 				}
 	 				else if(n1 < n2)
 	 				{
 	 					ret = -1;
 	 					cont = false;
 	 				}
 	 				//si les nombres ne sont pas identiques, mais font la meme taille
 	 				else if(n1 != 0)
 	 				{
 	 					ret = *pstart1 < *pstart2 ? -1 : 1;
 	 					cont = false;
 	 				}
 				}
 				else
 				{
 					//         v
 					//1 : abv00
 					//2 : abv0
 					//        ^
 					//si on a terminé les 2
 					if(*pstr1 == *pstr2 && *pstr1 == '\0')
 					{
 						ret = 0;
 						cont = false;
 					}
 					//si au moins une des deux n'est pas terminée
 					else
 					{
 						//si on a terminé la premiere mais pas la seconde
 						if(*pstr1 == '\0')
 						{
 							ret = -1;
 							cont = false;
 						}
 						//si on a terminé la seconde mais pas la premiere
 						else if(*pstr2 == '\0')
						{
							ret = 1;
							cont = false;
						}
 						else
 						{
 	 	 					//        v
 	 	 					//1 : abv098x
 	 	 					//2 : abv0d
 	 	 					//        ^
 							//les 2 sont encore en course ! : rien a faire, on continue
 						}
 					}
 				}
 			}
 		}
	}

	return ret;
}


/*
void strcmp_n_test()
{
	std::string f1, f2;
	int exp;
	f1 = "fichier"     ; f2 = "fichier"      ; exp = 0 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "fichier0"    ; f2 = "fichier"      ; exp = 1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "fichier"     ; f2 = "fichier0"     ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "fichier01"   ; f2 = "fichier0002"  ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "1"           ; f2 = "2"            ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "fichier01a"  ; f2 = "fichier0001b" ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "a01233"      ; f2 = "a00123"       ; exp = 1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "0"           ; f2 = "00"           ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "a01"         ; f2 = "a0012"        ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "f1A"         ; f2 = "f2A"          ; exp =-1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);
	f1 = "abv09558x"   ; f2 = "abv0765er"    ; exp = 1 ; printf("%s %s %d %d\n", f1.c_str(), f2.c_str(), strcmp_n(f1.c_str(), f2.c_str()), strcmp_n(f1.c_str(), f2.c_str()) == exp);

}
*/
