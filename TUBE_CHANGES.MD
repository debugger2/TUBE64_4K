# Tube64: история изменений (ветка `feature/hires-renderer`)

Цель: сделать порт Tube64 (SDL2, 64-бит) пригодным для высоких разрешений (1080p / 4K) вместо растягивания картинки 320x200.

## 1. Сборка и вывод в высоком разрешении
- Сборка через g++/MinGW (WSL Ubuntu, `x86_64-w64-mingw32-g++`, SDL2 mingw).
- Полноэкранный режим с чёрными полосами (`Screen Scale: 0` в `bin/tube.cfg`), переключение по F11.
- Линейное масштабирование вместо nearest, чтобы убрать «квадратную» размытость.

## 2. Новый рендерер тоннеля (`Game/hires.cpp`, `Game/hires.h`)
- Игра по-прежнему считает логику и рисует в буфер 320x200. Для вывода выбирается масштаб `S = min(w/320, h/200, 6.0)`; при `S < 1.5` включается старый путь.
- Тоннель рендерится заново в целевом разрешении по восстановленной геометрии (эллипсы колец `8192/(36+j)` x `5120/(36+j)`, 256 секторов) с билинейной фильтрацией текстуры `tube_graphics` и яркостью по глубине. Расчёт идёт в нескольких потоках (WinAPI).
- Слой 320x200 (HUD, спрайты) рисуется поверх как прозрачный оверлей: альфа 0 там, где пиксель совпадает со снимком тоннеля.

## 3. 3D-модели в высоком разрешении
- Вершины моделей (корабли, враги, препятствия, кристаллы) проецируются с дробной точностью, а треугольники растеризуются заново (`HR_DrawTri`): плоская, градиентная и текстурная закраска, цветовой ключ, «призрачная» прозрачность 33%.
- Суперсэмплинг: модели рисуются в слой с множителем и сглаживаются box-фильтром (`HR_CompositeLayer`), края получаются гладкими.
- Грани редких режимов (8–11, 26) пока рисуются старым растеризатором 320x200.

## 4. Звёзды
- Звёзды переделаны: рисуются в высоком разрешении, только там, где фон пустой.
- Сначала мелкие и многочисленные (количество растёт с разрешением); затем по отзыву («как пыль») стали крупнее, их стало меньше, и добавлен разброс яркости и размера.

## 5. Мягкие тени
- Все 3D-объекты отбрасывают размытую тень на поверхность тоннеля под собой (`HR_DrawShadows`): смещение `0.22*size`, размытие в 3 прохода box-фильтра на половинном разрешении, сила 0.75.

## 6. Освещение от выстрелов
- Пули подсвечивают стенки тоннеля (`HR_DrawBulletLights`), радиус `size*4.5 + 3*S`.
- Яркость блика уменьшена на 50% (множитель `1.1` -> `0.55`).

## 7. Longer view distance
- `Depth Stretch` (last setting of `bin/tube.cfg`, default 1.44, 1.0 = original): the tunnel rings and the depth of every object are stretched by the same factor (`HR_DepthK`, `Game/hires.cpp`; objects in `CPP_move_it`).
- The game logic still uses 16-bit depth, so spawn distances and speeds are unchanged. A real 32-bit depth would need a rewrite of about 30 depth updates and the level event triggers, and was not done.
- Stars are now tested per pixel against the hi-res tunnel (they no longer show over the tunnel).

## 8. Hotkeys (any time in the game, no cheat code)
- `=` / numpad `+`: add a life (`CPP_add_extra_life`), `I`: invincibility toggle (`hk_god`), `L`: finish the level (`race_finished`).
- The original cheat code (`jty` as the high score name) is untouched.

## Изменённые файлы
- `Tube64/Game/hires.cpp`, `Tube64/Game/hires.h` — новые.
- `Tube64/Game/tube.cpp` (кодировка cp1251) — интеграция рендерера, перехват отрисовки моделей, звёзд, теней, бликов.
- `Tube64/build64-windows.bat`, `Tube64/build64-linux.sh` — добавлена сборка `hires.cpp`.
- `Tube64/bin/tube.cfg`, `Tube64/bin/tube64.exe` — настройки и пересобранный бинарник.

## Не проверено
- Разрешение 4K, производительность в тяжёлых сценах, цвета пуль других видов оружия и второго игрока.
