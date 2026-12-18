# 2627_ESE_BUSRESEAUX_MENPIOT_LOISELET

1. Les adresses I²C possibles ont les 111011x
2. Le registre ID est le registre 0xD0 et l'adresse d'identification de la puce est number chip_id[7:0], soit 0x58
3. Le registre permettant de placer le composant en mode normal est le registre 0xF4 “ctrl_meas” et la valeur à rentrer est 0bxxxxxx11.
4. Les registres contenant l'étalonnage du composant sont les registres calib00 à calib25 aux adresses 0x88 à 0xA1 (calib0 aux adresses 0x88 à 0x89, etc)
5. Les registres contenant la température sont les registres 0xFA à 0xFC. On les lit du MSB au LSB.
6. Les registres contenant la pression sont les registres 0xF7 à 0xF9. On les lit du MSB au LSB.
7. L'algorithme de calcul est celui ci-dessous : 
<img width="1245" height="854" alt="image" src="https://github.com/user-attachments/assets/d7df761f-17ed-4b3e-ac0d-44f37e1b3bd9" />
