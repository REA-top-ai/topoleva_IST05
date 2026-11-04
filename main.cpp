#include <iostream>
#include <fstream>
using namespace std;

int main() {
    ifstream file("Rufous-Hummingbird.bmp", ios::binary);
    if (!file) {
        cout << "Не получилось открыть файл!" << endl;
        return 1;
    }

    // 1. Читаем заголовок(первые 54 байта)
    unsigned char header[54];
    file.read((char*)header, 54);

    cout << "Заголовок (54 байта):" << endl;
    for (int i = 0; i < 54; i++) {
        cout << (int)header[i] << " ";
    }
    cout << endl << endl;

    // 2. Достаём нужные числа из заголовка
    int dataOffset = *(int*)&header[10];   // где начинаются пиксели
    int width      = *(int*)&header[18];   // ширина
    int height     = *(int*)&header[22];   // высота
    int bits       = *(short*)&header[28]; // бит на пиксель

    cout << "Ширина: " << width << endl;
    cout << "Высота: " << height << endl;
    cout << "Бит на пиксель: " << bits << endl << endl;

    if (bits != 24) {
        cout << "Нужен 24-битный BMP" << endl;
        return 1;
    }

    // 3. Длина строки в файле кратна 4 байтам
    int rowSize = (width * 3 + 3) / 4 * 4;

    // Координаты 4 углов
    int xs[4] = {0, width - 1, 0, width - 1};
    int ys[4] = {height - 1, height - 1, 0, 0};
    string names[4] = {"Левый верхний", "Правый верхний", "Левый нижний", "Правый нижний"};

    // 4. Читаем каждый угловой пиксель
    for (int i = 0; i < 4; i++) {
        int pos = dataOffset + ys[i] * rowSize + xs[i] * 3;
        file.seekg(pos);

        unsigned char b, g, r;
        file.read((char*)&b, 1);
        file.read((char*)&g, 1);
        file.read((char*)&r, 1);

        // Яркость
        double brightness = 0.299 * r + 0.587 * g + 0.114 * b;

        cout << names[i] << " угол:" << endl;
        cout << "  Цвет RGB: " << (int)r << " " << (int)g << " " << (int)b << endl<< endl;
        cout << "  Яркость: " << brightness << endl<< endl;
    }

    file.close();
    return 0;
}