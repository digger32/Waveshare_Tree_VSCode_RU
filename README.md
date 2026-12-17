# Ёлочка на Waveshare RP2040-LCD-1.28

Новогодняя анимация для круглого экрана 240 × 240 пикселей. На ёлке мерцают огни, а наклон платы меняет направление снегопада. Проект написан на C++17 для Raspberry Pi Pico SDK 2.2.0.

[Подробная инструкция для macOS и Windows](Waveshare_Tree_VSCode_RU.pdf)   ·   [Репозиторий проекта](https://github.com/digger32/Waveshare_Tree_VSCode_RU)

## Готовые прошивки

| Файл в папке firmware | Что появится на экране |
| --- | --- |
| [waveshare_tree.uf2](firmware/waveshare_tree.uf2) | Ёлочка со звездой. Яркость 55%, 38 снежинок. |
| [tree_gift.uf2](firmware/tree_gift.uf2) | Подарок под ёлкой. Яркость 100%, 80 снежинок. |
| [tilt_test.uf2](firmware/tilt_test.uf2) | Ёлочка и индикатор наклона для проверки датчика. |

## Запись на плату

1. В репозитории выберите **Code → Download ZIP**, распакуйте архив и выберите один UF2. Запись заменит программу, которая сейчас запускается на плате.
2. Отключите питание. Зажмите **BOOT** и подключите плату к компьютеру USB-кабелем с передачей данных. Отпустите кнопку, когда появится диск **RPI-RP2**.
3. Скопируйте выбранный файл на RPI-RP2. Диск исчезнет, плата перезапустится. Оставьте её на две секунды в рабочем положении. При следующем включении держать BOOT не нужно.

## Сборка своей версии

1. Установите [VS Code](https://code.visualstudio.com/download) и расширение [Raspberry Pi Pico](https://marketplace.visualstudio.com/items?itemName=raspberry-pi.raspberry-pi-pico). На Mac установите инструменты Apple командой `xcode-select --install`.
2. Откройте папку `waveshare_tree` с файлом CMakeLists.txt. Нажмите F1 → **Raspberry Pi Pico: Import Pico Project**. Выберите SDK 2.2.0 и плату `pico`. Оставьте интеграцию CMake Tools выключенной.
3. Отредактируйте [settings.hpp](waveshare_tree/settings.hpp) или [scene.cpp](waveshare_tree/scene.cpp), сохраните изменения и выполните **Compile Project**. Скопируйте на RPI-RP2 новый файл `waveshare_tree/build/waveshare_tree.uf2`. Папка firmware при сборке не меняется.

## Настройки и проверка работы

## Как добавить подарок

В [scene.cpp](waveshare_tree/scene.cpp) найдите функцию `void init()`. Вставьте [код подарка](example/gift.txt) после вызова `tree();` перед циклом инициализации снежинок. Чтобы повторить вариант tree_gift.uf2, в settings.hpp задайте `brightness = 100` и `snowflakes = 80`. Пересоберите и запишите прошивку.

## Как задать ноль наклона

Поставьте плату на подставку и включите питание с отпущенной кнопкой BOOT. Около двух секунд не двигайте плату. Программа усреднит 16 стабильных отсчётов. Для повторной установки нуля выключите и включите питание в нужном положении.

При запуске на вертикальной подставке программа учитывает обе оси. Отклоняйте верхний край экрана влево и вправо. Для старта почти плашмя параметр `use_y_axis` выбирает X (false) или Y (true). Параметр `wind_sign = -1` меняет направление реакции на наклон.

В тестовой прошивке жёлтая черта означает установку нуля, движущийся квадрат показывает отклонение, красный крест указывает на отсутствие данных. Для возврата к обычной ёлочке запишите waveshare_tree.uf2.

## Если сборка не запускается

Если расширение не включается, откройте **Show Dependencies** и проверьте отключённые зависимости (с. 3 руководства). Путь к CMake и предупреждения IntelliSense разобраны на с. 8.

При сообщениях **Failed to download and install SDK** или **Failed to download and install toolchain** откройте **Help → Toggle Developer Tools → Console**. На [с. 10 руководства](Waveshare_Tree_VSCode_RU.pdf#page=10) описано, как восстановить подмодули Git и вручную установить [Arm GNU Toolchain 14.2.Rel1](https://armkeil.blob.core.windows.net/developer/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi.tar.xz) на Mac с чипом Apple.

Три прошивки собраны на macOS для RP2040 с Pico SDK 2.2.0 и Arm GNU Toolchain 14.2.Rel1. Сборка в Windows и работа всех трёх вариантов на физической плате требуют отдельной проверки.

## Автор и лицензия

© 2026 Сергей Курашкин. Руководство и снимки экрана с macOS. Условия распространения pico_sdk_import.cmake приведены в [SDK-LICENSE.txt](waveshare_tree/SDK-LICENSE.txt).
