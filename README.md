# Navidad_Retro
Descarga el archivo INO y mándalo a tu ESP32 para que puedas escuchar la navidad como antes lo hacías

Este archivo debe de compilarse y enviarse a un módulo ESP32 y tu módulo deberá tener un buzzer pasivo de 3v - 5v.

Por default los pines en el código son:

LED A = 25
LED B = 26
BUZZER = 23


Para cambiar de canción debes de presionar el botón BOOT.


Cuenta con 4 canciones:
1. Jingle bells
2. We wish you a merry christmas
3. Noche de paz
4. Deck the Halls


El repositorio cuenta con un archito HTML el cuál nos sirve para poder escuchar las canciones que van a sonar en nuestro ESP32, podemos modificar los _**ms**_ para hacer que nuestra música suene más rápida o más lenta, entre mayor sea la cantidad en _**ms**_ más lento se scuchará, menor número en _**ms**_ será más rápida.

