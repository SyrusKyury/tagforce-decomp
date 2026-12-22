# 5G.10.1 — Warning hygiene (PSPDEV)

**Base:** 5G.10.0 Custom Bounce, confermata in PPSSPP per la carta TOML 6830 con effetto Lua `return_to_hand`.

Questa revisione corregge **gli 11 warning effettivamente presenti nel log di compilazione fornito dall'utente** senza cambiare il comportamento degli effetti Lua, degli hook grafici, di CardInfo, della ricetta Fusione, dell'archetipo o delle opzioni di compilazione. Non disabilita `-Wall`, `-Wstrict-aliasing` o altri diagnostici.

Correzioni:

- `src/main.c`: conversione esplicita a `unsigned int` degli elementi `g_tf1_custom_group_count[]` per i quattro `%u` di `sceKernelPrintf`. Il tipo `uint32_t` del PSPDEV dell'utente è `unsigned long`, mentre `%u` vuole `unsigned int`. I contatori sono a 32 bit, quindi la conversione non perde valori.
- `vendor/pspmodbase/injector.h`: `LOWORD` e `HIWORD` ora copiano i 32 bit raw con `memcpy`. La precedente lettura come `uint32_t*` di un oggetto `float` violava strict aliasing. Il bit pattern di IEEE 754 rimane identico e le macro accettano ancora anche gli interi (`int32_t`).
- `vendor/pspmodbase/injector.c`: `va_start(ap, at)` al posto di `va_start(ap, instrCount)` perché `at` è l'ultimo parametro nominato in `MakeInline(size_t instrCount, uintptr_t at, ...)`. Correzione di potenziale comportamento indefinito; **vale la pena riprovare gli hook su PPSSPP**, anche se il comportamento dell'effetto 6830 non dipende direttamente da MakeInline.
- `vendor/pspmodbase/injector.c`: rimossa `instr_len` mai usata in `MakeInlineLI`.

Test aggiunto: `python3 tests/test_5g10_1_compiler_warnings.py`, che compila con `-O2 -Wall -Wextra -Werror -Wstrict-aliasing=2`, verifica i bit di float e interi e controlla le correzioni testuali; incluso in `make batch-check`.

**Verifica su Fedora + PSPDEV:** `make all` deve completarsi senza questi 11 warning; il compilatore `psp-gcc` non è disponibile nell'ambiente di generazione del pacchetto, quindi i risultati della build PSP e del runtime restano da verificare dall'utente.

**Installazione:** sostituire il progetto con questo ZIP, eseguire `make all`, quindi installare il nuovo `build/TF1Effects.prx` nel plugin PPSSPP. Conservare in `PSP/PLUGINS/TF1Effects/cards/` i TOML, i GIM e gli `effect.lua` della configurazione funzionante; il `make all` del progetto crea un release tree ma NON installa automaticamente l'archivio dell'utente.

**Prossima milestone (non implementata):** collegare evento reale di Evocazione tramite Fusione al Lua 6830 e limitare l'attivazione coerentemente con il testo della carta; quindi allargare la selezione a Magie e Trappole, oggi non incluse da `ctx:monsters("both")`.
