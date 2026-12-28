/* Display only. Preserve wire values, numeric fields, units and unknown PRG text. */
#include <string.h>
static const struct {const char *es,*en,*ru;} translations[]={
    {"Volver a las pantallas de serie","Back to the standard screens","Вернуть стандартные экраны"},
#ifdef N57_BMW_LIST_TEXT /* menu entry and BMW lists */
    {"Este motor no da estos valores","This engine does not provide these values","Этот двигатель не даёт этих данных"},
    {"No se pudo iniciar el servicio","Could not start service","Не удалось запустить сервис"},
    {"Segunda centralita de motor","Second engine ECU","Второй блок двигателя"},
    {"Vista grafica","Graphic view","Графический вид"},
    {"Registro CSV","CSV log","Журнал CSV"},
    {"Inactiva","Inactive","Неактивна"},
    {"Averias","Fault codes","Коды ошибок"},
    {"Volver","Back","Назад"},
    {"AVISO","WARNING","ВНИМАНИЕ"},
#endif
    {"mg/ciclo","mg/cycle","мг/цикл"},
    {"Arriba/abajo: indicador   Der: asignar favorito   Izq: cambiar hueco","Up/down: gauge   Right: set favorite   Left: change slot","Вверх/вниз: прибор   Вправо: в избранное   Влево: слот"},
    {"Falta perfil ECU verificado / no se consulta el motor","No verified ECU profile / engine not queried","Нет проверенного профиля ЭБУ / двигатель не опрашивается"},
    {"Trabajo ECU rechazado / reintentando identificacion","ECU job rejected / retrying identification","ЭБУ отклонил запрос / повтор определения"},
    {"Escala normalizada 0-100%  /  ventana de 5 minutos","Normalized scale 0-100%  /  5-minute window","Шкала 0-100%  /  окно 5 минут"},
    {"Conexion ECU perdida / reintentando identificacion","ECU disconnected / retrying identification","ЭБУ отключён / повтор определения"},
    {"Registro detenido: almacenamiento no disponible","Logging stopped: storage unavailable","Запись остановлена: нет носителя"},
    {"Sin respuesta de la ECU / poner contacto","No reply from the ECU / switch the ignition on","ЭБУ не отвечает / включите зажигание"},
    {"Servicio de diagnosis no disponible","Diagnosis service unavailable","Сервис диагностики недоступен"},
    {"Identificando ECU","Identifying ECU","Определение ЭБУ"},
    {"ECU identificada / valores de solo lectura","ECU identified / read-only data","ЭБУ определён / только чтение"},
    {"Operacion anterior pendiente de confirmar","Previous operation pending","Предыдущая операция не завершена"},
    {"Registro desactivado: error de escritura","Logging disabled: write error","Запись отключена: ошибка записи"},
    {"ECU sin perfil de lectura compatible","No compatible ECU read profile","Нет подходящего профиля ЭБУ"},
    {"Registros exportados a USB / CFW_DATA","Logs exported to USB / CFW_DATA","Журналы выгружены на USB / CFW_DATA"},
    {"No se pudieron exportar registros","Could not export logs","Не удалось выгрузить журналы"},
#ifndef N57_PRODUCTION
    {"DEMO - sin conexion al vehiculo","DEMO - vehicle offline","ДЕМО - автомобиль не подключён"},
#endif
    {"No se pudieron guardar ajustes","Could not save settings","Не удалось сохранить настройки"},
    {"Sin identificacion verificada","Identity not verified","Не определён"},
    {"AVISO PERSONAL / refrigerante","CUSTOM WARNING / coolant","ПРЕДУПРЕЖДЕНИЕ / охл. жидкость"},
    {"Reiniciar maximos de sesion","Reset session peaks","Сбросить пики сессии"},
    {"Aviso personal refrigerante","Coolant warning","Предупреждение ОЖ"},
    {"Falta perfil ECU verificado","No verified ECU profile","Нет проверенного профиля ЭБУ"},
#ifndef N57_PRODUCTION
    {"N57 3.0 / datos simulados","N57 3.0 / simulated data","N57 3.0 / имитация данных"},
#endif
    {"Registro CSV: desactivado","CSV logging: off","Запись CSV: выкл."},
    {"Exportar registros a USB","Export logs to USB","Выгрузить журналы на USB"},
    {"Importar pantallas del USB","Import screens from USB","Загрузить экраны с USB"},
    {"no hay CFW_DATA/n57-monitor/screens.txt","no CFW_DATA/n57-monitor/screens.txt","нет CFW_DATA/n57-monitor/screens.txt"},
    {"no es un fichero de pantallas","not a screens file","это не файл экранов"},
    {"pantallas importadas","screens imported","экраны загружены"},
    {"pantallas de serie","standard screens","стандартные экраны"},
    {"no se pudo guardar","could not save","не удалось сохранить"},
    {"fichero demasiado grande","file too large","файл слишком большой"},
    {"palabra desconocida","unknown word","неизвестное слово"},
    {"valor desconocido","unknown value","неизвестное значение"},
    {"numero incorrecto","wrong number","неверное число"},
    {"fuera de la pantalla","outside the screen","за пределами экрана"},
    {"encima de otro elemento","on top of another item","поверх другого элемента"},
    {"escala incorrecta","wrong scale","неверная шкала"},
    {"demasiados elementos","too many items","слишком много элементов"},
    {"titulo incorrecto","wrong title","неверный заголовок"},
    {"falta contenido","something is missing","чего-то не хватает"},
    {"linea fuera de lugar","line in the wrong place","строка не на месте"},
    {"linea","line","строка"},
    {"AVISO PERSONAL / aceite","CUSTOM WARNING / oil","ПРЕДУПРЕЖДЕНИЕ / масло"},
    {"Registro CSV: activado","CSV logging: on","Запись CSV: вкл."},
    {"AVISO PERSONAL / turbo","CUSTOM WARNING / boost","ПРЕДУПРЕЖДЕНИЕ / наддув"},
    {"Aviso personal aceite","Oil warning","Предупреждение масла"},
    {"Sin maximo registrado","No peak recorded","Пик не записан"},
    {"Aviso personal turbo","Boost warning","Предупреждение наддува"},
    {"Turbo objetivo abs.","Target boost (abs.)","Заданный наддув (абс.)"},
    {"ECU sin identificar","ECU not identified","ЭБУ не определён"},
    {"Desde regeneracion","Since regeneration","После регенерации"},
    {"Admision absoluta","Intake pressure (abs.)","Давление впуска (абс.)"},
    {"Potencia estimada","Estimated power","Расчётная мощность"},
    {"Maximo de sesion","Session peak","Пик сессии"},
    {"Diferencial DPF","DPF pressure drop","Перепад давления DPF"},
    {"Diferencial DPF filtrado","DPF pressure drop filtered","Перепад DPF фильтр."},
    {"Diferencial DPF sin corregir","DPF pressure drop uncorrected","Перепад DPF без корр."},
    {"Turbo relativo","Boost (gauge)","Наддув (изб.)"},
    {"Rail objetivo","Target rail pressure","Заданное давление в рампе"},
    {"Refrigerante","Coolant","Охл. жидкость"},
    {"Potencia: CV","Power: PS","Мощность: л.с."},
    {"Potencia: kW","Power: kW","Мощность: кВт"},
    {"Atmosferica","Atmospheric pressure","Атмосферное давление"},
    {"Caudal aire","Air flow","Расход воздуха"},
    {"Entrada DPF","DPF inlet","Вход DPF"},
    {"Regenerando","Regeneration","Регенерация"},
    {"TURBO / BAR","BOOST / BAR","НАДДУВ / БАР"},
    {"desactivado","off","выкл."},
    {"Conduccion","Driving","Езда"},
    {"Acelerador","Accelerator","Педаль газа"},
    {"Avance encendido","Ignition advance","Угол зажигания"},
    {"Lambda banco 1","Lambda bank 1","Лямбда ряд 1"},
    {"Lambda banco 2","Lambda bank 2","Лямбда ряд 2"},
    {"Mariposa","Throttle","Дроссель"},
    {"Baja presion gasolina","Low fuel pressure","Низкое давление топлива"},
    {"Gasolina","Petrol","Бензин"},
    {"Velocidad GPS","GPS speed","Скорость GPS"},
    {"Presentacion: vista general","Layout: overview","Вид: обзор"},
    {"Presentacion: salud","Layout: health","Вид: состояние"},
    {"Presentacion: temperaturas","Layout: temperatures","Вид: температуры"},
    {"Presentacion: fuerza G","Layout: G-force","Вид: перегрузки"},
    {"Presentacion: 0-100","Layout: 0-100","Вид: 0-100"},
    {"Lambda","Lambda","Лямбда"},
    {"Potencia / Par","Power / Torque","Мощность / Момент"},
    {"Velocidad","Speed","Скорость"},
    {"Idioma: automatico","Language: Auto","Язык: авто"},
    {"Idioma: ingles","Language: English","Язык: English"},
    {"Idioma: ruso","Language: Russian","Язык: русский"},
    {"Turbo","Boost","Наддув"},
    {"Revoluciones","Rpm","Обороты"},
    {"Presentacion: relojes","Layout: gauges","Вид: стрелки"},
    {"Presentacion: digital","Layout: digital","Вид: цифры"},
    {"Presentacion: barras","Layout: bars","Вид: шкалы"},
    {"Presentacion: minima","Layout: minimal","Вид: минимум"},
    {"Presentacion: M Performance","Layout: M Performance","Вид: M Performance"},
    {"Correccion","Correction","Коррекция"},
    {"Diagnosis","Diagnostics","Диагностика"},
    {"Par motor","Engine torque","Момент двигателя"},
    {"Inyeccion","Injection","Впрыск"},
    {"Graficas","Charts","Графики"},
    {"Admision","Intake","Впуск"},
    {"favorito","favorite","избранное"},
    {"Inactiva","Inactive","Неактивна"},
    {"Mariposa","Throttle","Дроссель"},
    {"Ajustes","Settings","Настройки"},
    {"Aceite","Oil","Масло"},
    {"Escape","Exhaust","Выхлоп"},
    {"Hollin","Soot","Сажа"},
    {"Ceniza","Ash","Зола"},
    {"Origen","Source","Источник"},
    {"Activa","Active","Активна"},
    {"Motor","Engine","Двигатель"},
    {"de 3","of 3","из 3"},
    {"CV","PS","л.с."},
#ifdef N57_BMW_LIST_TEXT
    {"Desde","From","От"},
#endif
};
static int letter(char c){return (c>='a' && c<='z') || (c>='A' && c<='Z');}
static const char *display_text(const char *s,int spanish,char *out,size_t cap)
{
 size_t i,n=0;
 if(spanish || !s || !*s)return s;
 while(*s && n+1<cap){
  if(letter(*s)){
   for(i=0;i<sizeof translations/sizeof translations[0];i++){
    const char *key=translations[i].es;
    size_t k;
    if(*s!=*key)continue;
    k=strlen(key);
    if(!strncmp(s,key,k) && !letter(s[k])){
     const char *v=n57_russian && translations[i].ru?translations[i].ru:translations[i].en;
     while(*v && n+1<cap)out[n++]=*v++;
     s+=k;break;
    }
   }
   if(i<sizeof translations/sizeof translations[0])continue;
   while(letter(*s) && n+1<cap)out[n++]=*s++;
  }else out[n++]=*s++;
 }
 out[n]=0;
 return out;
}
