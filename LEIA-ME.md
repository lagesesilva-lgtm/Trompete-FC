# Trompete FX (iPhone e Windows)

Correção de afinação por nota (microfone, Silent Brass e voz), harmonia diatônica com duas vozes
(trompete, trombone, saxes alto/tenor/barítono e voz natural), tom automático, 16 presets com nome
e controle pelo M-VAVE Chocolate.

O mesmo motor de áudio do plugin JSFX v11, traduzido para C++ (JUCE). O resultado é idêntico
ao do REAPER, amostra por amostra.

## O que o GitHub gera (aba **Actions**)
- **TrompeteFX-iPhone-ipa**: `TrompeteFX.ipa` para instalar com o AltStore. É um app que
  funciona sozinho e também como plugin **AUv3** (AUM, Loopy Pro etc.).
- **TrompeteFX-Windows**: plugin VST3 + app para Windows (funciona no Cantabile Lite, que é gratuito).

## Como usar no iPhone
1. Ligue a interface (JOYO) no iPhone e use fones ou a mesa de som. O alto-falante do iPhone
   dá microfonia.
2. Ao abrir o app pela primeira vez, toque em **"Unmute Input"** na faixa amarela do topo.
   O app silencia a entrada por segurança, contra microfonia.
3. **BT MIDI** (canto superior direito): pareia o Chocolate por Bluetooth.
4. **MIDI Learn**: **segure** um botão da tela (HARMONIA, CALIBRAR, MODO, < ou >) e depois
   aperte o botão do Chocolate que deve controlá-lo. Deixe os botões do Chocolate no modo
   *momentâneo*.
5. Mensagens **Program Change 0–15** vindas do Chocolate escolhem direto os presets 1–16.

## Créditos das amostras (todas CC0 / domínio público)
- Trombone: VSCO 2 Community Edition (Versilian Studios)
- Sax alto: Karoryfer Weresax · Sax barítono: Karoryfer Bear Sax
- Sax tenor: VCSL (Versilian Community Sample Library)

## Licença
O código usa o JUCE 8 (licença AGPLv3 para projetos abertos). Mantenha este repositório **público**.
