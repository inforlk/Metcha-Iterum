# Metcha Iterum: Manual

[English](MANUAL.md) · [Volver al README](../README.md)

Metcha Iterum es una voz de percusión y drones para VCV Rack 2 hecha solo con
dientes de sierra. Un disparo lanza una envolvente de ataque y caída; la envolvente
da forma al volumen y, a través de **Bash**, al timbre. Con ENVELOPE a tope la voz
suena libre, como un oscilador.

## 1. Generación del sonido

Elige el motor con el botón **SKIN / LIQUID / METAL** (LED verde / ámbar / rojo):

* **Skin:** seis osciladores de diente de sierra en la serie armónica (1×, 2×, … 6×
  el tono), sumados. Cada uno tiene su propia caída: los agudos se apagan antes, así
  que el golpe empieza brillante y termina redondo.
* **Liquid:** Skin con envolvente de tono. Cada golpe empieza hasta 2,2 octavas más
  arriba y baja hasta el tono fijado. La bajada es más corta con ENVELOPE corto.
* **Metal:** dos cadenas de tres osciladores. En cada cadena el tercero modula la
  fase del segundo y el segundo la del primero, con relaciones inarmónicas; los
  moduladores se apagan antes que las portadoras. Cada oscilador son dos sierras a
  la misma frecuencia sumadas, una forma entre sierra y cuadrada.

**BASS / ALTO / TREBLE** (LED verde / ámbar / rojo) sube el tono 0, 2 o 4 octavas.

**Frecuencia de muestreo variable:** el motor no trabaja a la frecuencia de Rack.
Trabaja a un múltiplo entero de la frecuencia de su oscilador más grave (entre unas
1,6 y 3,5 veces la de Rack), así que el aliasing de las sierras, de Smash y de Saw
Mod cae sobre los armónicos de la nota. Los ajustes no armónicos (Metal,
Profundity) conservan algo de carácter de aliasing, a propósito. El resultado vuelve
a la frecuencia de Rack con un filtro sinc con ventana de alta calidad, que no añade
aliasing propio (10 muestras de latencia, compensadas en la envolvente).

## 2. Controles

* **PITCH:** C1 × 2^mando, de 2 octavas por debajo de C1 a 5 por encima (por defecto C2,
  65,4 Hz). La entrada PITCH es 1 V/oct y se suma al mando. Clic derecho → *Pitch
  knob in semitone steps* para afinar por semitonos.
* **ENVELOPE:** tiempo de caída, de 6 ms (un golpe corto) a 6 s, exponencial. El
  ataque es de 0,4 ms. Un disparo nuevo reinicia la envolvente desde donde está, sin
  clics. Los últimos grados (todo a la derecha) son **modo libre**: la envolvente ya
  no toca el volumen y la voz suena siempre; un disparo reinicia en seco los
  osciladores (útil para efectos tipo sync) y sigue lanzando la envolvente para ENV
  OUT y Bash (caída de 6 s).
* **LPF:** filtro paso bajo hecho con dos filtros de 2 polos sin resonancia en
  serie. El corte sigue al tono: todo a la izquierda queda justo por debajo del
  fundamental, y se abre 9,5 octavas. Todo a la derecha el filtro se quita.
* **SAW MOD:** cada sierra x (0…1) pasa a ser Frac((2·s + 1)·x): un diente en 0,
  hasta tres a tope; barridos tipo PWM y sync.
* **SMASH:** la onda sumada se multiplica hasta 12 veces y se envuelve de vuelta a
  su rango (módulo), en vez de plegarse. Suave al principio, áspero a tope.
* **PROFUNDITY:** mezcla un segundo juego de osciladores desfasados medio ciclo y
  algo desafinados (chorus), y hace que la frecuencia de muestreo derive al azar,
  lo que desafina toda la voz. La entrada DEEP es su CV.
* **BASH:** atenuversor de la envolvente. A las 12:00 no hace nada; a la derecha la
  envolvente se suma a SMASH, PROFUNDITY y LPF, a la izquierda se resta.
* **HIT:** pincha en cualquiera de las dos luces naranjas para disparar a mano.

## 3. Entradas y salidas

| Jack | Rango |
|---|---|
| PITCH | 1 V/oct, se suma al mando |
| TRIG | Disparo o gate, flanco de subida por encima de 1,8 V (rearme por debajo de 0,6 V) |
| ENVELOPE, LPF, SAW MOD, SMASH, DEEP | 0–5 V = todo el recorrido del mando, sumado al mando |
| BASH | −5…+5 V = todo el recorrido del atenuversor, sumado al mando |
| S/L/M, B/A/T | 0–1,67 V: lo del botón; 1,67–3,33 V: un paso más; 3,33–5 V: dos pasos más |
| OUT | Audio, hasta unos ±7 V |
| ENV OUT | Envolvente, 0–5 V |

**Polifonía:** el número de canales en PITCH o TRIG (el mayor, hasta 16) fija el
número de voces. Las demás CV se leen por voz; un cable mono vale para todas.

## 4. Luces

* Dos luces rojas arriba: las dos encendidas un segundo al arrancar; después,
  izquierda = envolvente, derecha = nivel de salida.
* Dos luces naranjas HIT: destellan con cada disparo o clic.
* Luz verde / ámbar / roja junto a cada botón hexagonal: motor actual (Skin /
  Liquid / Metal) y registro (Bass / Alto / Treble), incluido lo que suma la CV.

## 5. Menú del clic derecho

* *Pitch knob in semitone steps*
* *Skin / Liquid / Metal* y *Bass / Alto / Treble*: elegir directamente.
