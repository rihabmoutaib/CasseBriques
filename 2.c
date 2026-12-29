#include<stdio.h>	
void echange(int *a, int *b){
	int z;
	z=*a;
	*a=*b;
	*b=z;
}
main(){
	int x=33 , y=22;
	printf ("les valeurs avant l'echange: x=%d ,y=%d",x,y);
	echande(x,y);
	printf ("les valeurs apres l'echange: x=%d ,y=%d",x,y);
}

