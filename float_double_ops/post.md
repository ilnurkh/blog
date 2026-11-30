Попалась в глубине профиля функция, которая начиналась примерно так
```
 const double normCoeff = 1.0 + 20.0 * ((double)elapsed.GetMicroSeconds() / (double)maxTimeOut.GetMicroSeconds());
```
И что-то захотелось прикопаться: ну зачем тут вообще double, одинарной точности явно за глаза. А есть ли аргументы? Решил сваять, в первом tu:
```
uint64_t DoCalcDouble(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout) {
    const double normCoeff = 1.0 + 20.0 * ((double)elapsed / (double)maxTimeOut);
    return nextTimeout * normCoeff;
}

uint64_t DoCalcFloat(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout) {
    const float normCoeff = 1.0f + 20.0f * ((float)elapsed / (float)maxTimeOut);
    return nextTimeout * normCoeff;
}
```
В main
```
    auto actionsStarted = std::chrono::high_resolution_clock::now();

    for(size_t i = 0; i != size_t(1e8); ++i) {  
        f(1e6, 10e6, 30e6);
    }
    auto actionsFinished = std::chrono::high_resolution_clock::now();
```
И ...
```
done for DoCalcDouble ; m-ticks: 245.238
done for DoCalcFloat ; m-ticks: 618.764
```

Wtf? К тому что измеримого профита не будет я был морально готов - но это то откуда. Полез в [годболт](https://godbolt.org/z/cGjjWba33) - и конечно DoCalcFloat прямо длиннее.
Возможно вы тоже удивитесь, вспомня - float32 - не помещает uint64 не просто с потерей точности, а в порядок - у нас предел то 2^55. Но ветвления не поэтому - ветвления из-за того что CVTSI2SS - работает со знаковыми входами, поэтому отдельные ветки для разных знаков (то есть больше кода потому, что тип unsigned). Но и то и другое - не так важно, и лишь отвлечение.

Проблема в том что для инструкции [CVTSI2SS](https://www.felixcloutier.com/x86/cvtsi2ss): The destination operand is an XMM register. The result is stored in the **low doubleword** of the destination operand, and the upper three doublewords are **left unchanged**.

И это внезапным образом создаёт для планировщика ядра процессора зависимость: в цикле проверки выше два последовательных вызова DoCalcFloat - зависят на XMM регистре. Процессор считает что первый CVTSI2SS нельзя запускать, пока не прошла прошлай операция на xmmm0 регистром. В double варианте такого нет, потому что там нет операций, не перезаписывающих полностью регистр.

Если вставить перед вызовом float-версии
```
    asm volatile(
    "xorps %%xmm0, %%xmm0\n\t"
    "xorps %%xmm1, %%xmm1"
    ::: "xmm0", "xmm1");
``` - вставляя явную операцию перезаписи регистра, то скорости выравниваются.

Этот эффект конечно во многом артефакт этого бенчмарка: мы ни как не используем тут результаты функции, и инлайнить компилятору тут тоже не даём.
