<div align="center">

[English](README.md) · **Español**

<img src="docs/banner-es.png" alt="Re-Sonar. Tu sonido. Tus aparatos. Sin límites. Compatible con GameDAC Gen 2." width="100%">

**Un mezclador de audio virtual para Windows que te deja usar cualquier aparato que tengas.**<br>
Música, juegos, chat y media, cada uno con su barra, sus efectos y su salida. De cualquier marca.

<img src="docs/b-version-es.svg" alt="versión 0.9.2 beta"> <img src="docs/b-windows-es.svg" alt="Windows 11"> <img src="docs/b-dac-es.svg" alt="GameDAC Gen 2"> <img src="docs/b-precio-es.svg" alt="precio: gratis"> <img src="docs/b-codigo-es.svg" alt="C++17">

<a href="https://ko-fi.com/keconken"><img src="docs/kofi-es.svg" alt="Invítame un café en Ko-fi" height="40"></a>

</div>

> [!WARNING]
> Re-Sonar está en beta y puede tener fallos. Si algo falla, abre un [issue](../../issues).

## Por qué lo hice
Mis amigos y yo estábamos cansados de que Sonar decidiera qué podíamos hacer con nuestros propios aparatos. Quería un mezclador que aceptara lo que yo conectara, sea un DAC, una diadema USB, unos audífonos Bluetooth o unas bocinas normales, y que me dejara mandar cada sonido adonde quiera.

Así que lo hice. Es para mis amigos y para toda la comunidad que está igual de cansada.

## Míralo funcionando
<img src="docs/demo-es.gif" alt="Mover una barra, arrastrar una app a otro canal, elegir el aparato de cada canal, calibrar el micrófono y cambiar la pantalla del GameDAC" width="100%">

## Cada sonido adonde tú quieras
<img src="docs/flujo-es.gif" alt="Spotify, Fortnite, Discord y YouTube pasan por sus canales y cada canal cambia de aparato" width="100%">

Cada app va a un canal y cada canal suena por el aparato que elijas. La música por las bocinas y el juego por la diadema, a la vez. Para mover una app, arrástrala.

## Compatible con el GameDAC Gen 2 de SteelSeries
<img src="docs/dac-es.gif" alt="Las pantallas que Re-Sonar dibuja en el GameDAC Gen 2: mezcla, ChatMix, radar, agujas, canción, batería y ondas" width="100%">

- **Su pantalla.** Catorce diseños: tu mezcla, la canción que suena, un radar, agujas, la hora, tus baterías, tu PC, tu propio texto, imagen o GIF. Puedes rotar varios.
- **Su rueda.** El ChatMix pone de un lado el canal que elijas y del otro todo lo demás. ¿No tienes los audífonos en el DAC? Su rueda también puede mover tu mezcla o General.
- **Sus ajustes.** Sidetone, ganancia, volumen del micrófono, brillo y salida trasera, desde el programa.
- **Su volumen.** El volumen de Windows no hace nada en este DAC. Con Re-Sonar sí.

> [!NOTE]
> Cierra SteelSeries GG primero: solo un programa puede controlar el DAC a la vez. La pantalla está probada en un GameDAC Gen 2 real. La rueda del ChatMix todavía se está afinando en esta beta. El DAC del Arctis Nova Pro usa el mismo protocolo, pero nadie lo ha probado aún.

## Un micrófono que suena como tú
<img src="docs/microfono-es.png" alt="Página del micrófono con calibración, grabación antes y después, planes de voz, ecualizador y tono de voz" width="100%">

- **Calíbralo con un botón.** Tres segundos callado y siete hablando. Ajusta tu nivel y cuánto ruido quitar, y se puede deshacer.
- **Oye la diferencia.** Graba cinco segundos y escúchalos con efectos y sin ellos.
- **El ruido se quita en tu PC.** Tu voz no se manda a ningún lado.
- **Planes de voz.** Llamada, Natural, Voz profunda, Radio, Podcast, Clara y más. Ponle a uno una tecla o un botón del mouse.

## Siempre a la vista
<img src="docs/addons-es.png" alt="Add-ons: batería flotante y menú rápido flotante" width="100%">

- **Batería flotante.** De tus audífonos, mouse, teclado o control, si se la dicen a Windows. Te avisa cuando a uno le queda poca.
- **Menú rápido flotante.** Tus barras encima del juego, para moverlas sin salir de él.
- Cada add-on tiene una tuerca para cambiar el tamaño, la transparencia y lo que enseña.

## Cómo usarlo
1. Descarga el instalador desde [Releases](../../releases).
2. Ábrelo, elige español o inglés y pulsa **Instalar**. Si Windows pregunta por un controlador de VB-Audio, acéptalo.
3. Reinicia si te lo pide. Re-Sonar se abre y pone tus apps en sus canales.

> [!TIP]
> Si Windows muestra un aviso azul, pulsa **Más información > Ejecutar de todas formas**. Sale porque el instalador no está firmado.

Las versiones nuevas te salen dentro del programa. Las descarga de esta página y comprueba que el archivo sea idéntico al publicado antes de instalar.

## ¿Qué hace?
| | |
|---|---|
| **Canales** | General y hasta 4 canales con su nombre, color, icono y aparato |
| **Micrófonos** | Hasta 2, cada uno con sus efectos |
| **Ecualizador** | 8 bandas por canal, micrófono y audífono, con planes listos |
| **Espacio** | 3D, 8D, graves, amplitud, reverberación y voces por canal |
| **Audífonos** | Un perfil de sonido para cada uno |
| **Escenas** | Guarda la mezcla entera y vuelve a ella con un clic |
| **Sonidos** | Doce sonidos para que los oigan tus amigos, o solo tú |
| **Salida fija** | Si otro programa te cambia la salida, Re-Sonar la devuelve |
| **Atajos** | Silenciar, volumen, menú rápido y planes de voz desde cualquier juego |
| **Apariencia** | Grafito, OLED o Cristal. Arrastra las secciones del lado y ponlas en tu orden |

## ¿Con qué funciona?
| | |
|---|---|
| **Sistema** | Windows 11. Sin probar en Windows 10 |
| **Aparatos de sonido** | Cualquiera que Windows reconozca: USB, Bluetooth, jack, HDMI o DAC |
| **GameDAC Gen 2** | Pantalla, rueda, volumen y ajustes |
| **Batería** | Logitech PRO X 2 LIGHTSPEED, algunos mouse Pulsar, controles de Xbox y aparatos Bluetooth cuya batería salga en Windows |

## Preguntas frecuentes
**¿Necesito SteelSeries GG o Sonar?**
No. Si tienes un GameDAC, deja GG cerrado mientras usas Re-Sonar.

**¿Necesito algo de SteelSeries?**
No. Lo del GameDAC es un extra.

**¿Qué pone el instalador en mi PC?**
Re-Sonar y los cables virtuales de VB-Audio, que descarga de la página de VB-Audio. Los cables son los que permiten que cada app vaya por su lado.

**¿Usa internet?**
Solo para descargar los cables al instalar y para ver si hay una versión nueva aquí. Esa revisión se puede apagar. No manda tu audio ni tus datos.

**¿Cómo lo quito?**
Desde Configuración de Windows > Aplicaciones. Los cables de VB-Audio se quedan, por si otro programa los usa.

**¿Dónde están mis ajustes?**
En `%APPDATA%\Re-Sonar`, en tu PC. Puedes exportarlos desde Ajustes.

## Compilarlo desde el código (desarrolladores)
> [!NOTE]
> No necesitas esto para usar Re-Sonar. Crea el `.exe` desde Linux o WSL.

```bash
sudo apt install g++-mingw-w64-x86-64 python3
git clone https://github.com/kconken16/Re-Sonar
cd Re-Sonar
bash build.sh          # out/Re-Sonar.exe
```

`instalador.sh` también necesita `out/ruido.zip`, con la librería que quita el ruido, compilada desde [`ruido`](ruido). Las imágenes de esta página salen de [`docs/diseno`](docs/diseno) y muestran la interfaz real con datos de ejemplo.

## Apoya el proyecto
Hago estas herramientas en mi tiempo libre y las comparto gratis. Si Re-Sonar te sirve, puedes invitarme un café.

<a href="https://ko-fi.com/keconken"><img src="docs/kofi-es.svg" alt="Invítame un café en Ko-fi" height="40"></a>

¿Sin café? Una estrella o pasárselo a un amigo también ayuda.

## Créditos
Los cables virtuales son de [VB-Audio](https://vb-audio.com), que los ofrece como donationware. Si los usas, considera apoyarlos. Lo demás en que me apoyé está en [THIRD_PARTY.md](THIRD_PARTY.md).

Hecho por [@kconken16](https://github.com/kconken16) con ayuda de Claude. Sin relación con SteelSeries ni VB-Audio. SteelSeries, GameDAC y Arctis son marcas de sus dueños.
