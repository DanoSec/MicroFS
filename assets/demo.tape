# Fichero de salida
Output assets/demo.mp4

# Configuración visual
Set Shell "bash"
Set Width 1050
Set Height 650
Set FontSize 20
Set FontFamily "JetBrainsMono Nerd Font"
Set Theme "Catppuccin Mocha"
Set Padding 14
Set Framerate 30

# Configuración de la escritura
Set TypingSpeed 80ms

# Arranque del simulador
Type "make run"
Enter
Sleep 2s

# Listado de ficheros
Type "ls"
Enter
Sleep 2s

# Lectura de un fichero
Type "cat HOLA.txt"
Enter
Sleep 2s

# Limpieza de la terminal
Type "clear"
Enter
Sleep 500ms

# Estado inicial de la partición
Type "info"
Enter
Sleep 3s

Type "bytemaps"
Enter
Sleep 3s

# Copia de un fichero multibloque
Type "cp BelloGal.txt copia.txt"
Enter
Sleep 1s

# Listado actualizado de ficheros
Type "ls"
Enter
Sleep 3s

# Limpieza de la terminal
Type "clear"
Enter
Sleep 500ms

# Estado de la partición tras la copia
Type "info"
Enter
Sleep 3s

Type "bytemaps"
Enter
Sleep 3s

# Limpieza de la terminal
Type "clear"
Enter
Sleep 500ms

# Lectura del fichero copiado
Type "cat copia.txt"
Enter
Sleep 5s

# Introducción de un comando ilegal
Type "date"
Enter
Sleep 2s

# Salida del simulador
Type "exit"
Enter
Sleep 2s
