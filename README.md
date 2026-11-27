# Stylizator
Na bazie artykułu **Cubic Stylization.** 
```
    WSAD - poruszanie sie kamerą
    Myszka prawy przycisk - obracanie się kamerą
    Myszka lewy przycisk - obracanie modelem
    +,- - Zoom
    N - Wykonanie pojedynczego kroku algorytmu
    Esc - wyjscie z programu/przewrwanie iteracji
```

## Build options

Wygenerowanie plików budowania w folderze 'build'
`cmake -S . -B build`
Skompilowanie projektu
`cmake --build build`

**Uwaga:** Projekt wymaga zainstalowanych bibliotek takich jak: OpenGL, GLFW, GLAD, Eigen3, libigl, Assimp oraz Boost (Program Options).
## cmd-line arguments:
```

  -h [ --help ]      Wyświetl pomoc i listę argumentów.
  -i [ --input ]     Ścieżka do pliku wejściowego (domyślnie: ./models/sphere/s.obj).
  -o [ --output ]    Ścieżka do zapisu pliku wyjściowego (domyślnie: stylized_model.obj).
  -l [ --lambda ]    Parametr lambda określający siłę "sześcienności" (domyślnie: 0.6).
  -x [ --rotX ]      Początkowa rotacja wokół osi X w stopniach (domyślnie: 0).
  -y [ --rotY ]      Początkowa rotacja wokół osi Y w stopniach (domyślnie: 0).
  -z [ --rotZ ]      Początkowa rotacja wokół osi Z w stopniach (domyślnie: 0).
```
Przykładowe odpalenie : ./build/main -i models/shiva/source/Nataraja.obj -o models_out/shiva-l2-y45 0.2 -y 45
