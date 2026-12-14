<p align="center">
  <img src="assets/banner.svg" alt="ue5-combat-feel: lock-on, hit stop, camera shake and hit reactions for Unreal Engine 5" width="100%" />
</p>

<p align="center">
  <a href="https://github.com/cagatyllc/ue5-combat-feel/actions/workflows/ci.yml"><img src="https://github.com/cagatyllc/ue5-combat-feel/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <img src="https://img.shields.io/badge/Unreal%20Engine-5.3%2B-0E1128?logo=unrealengine&logoColor=white" alt="Unreal Engine 5.3+" />
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/tests-47%20passing-7ee787" alt="47 tests passing" />
  <img src="https://img.shields.io/badge/Blueprint-friendly-86A8E7" alt="Blueprint friendly" />
  <img src="https://img.shields.io/badge/license-MIT-91EAE4" alt="License: MIT" />
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> •
  <a href="#lock-on">Lock-on</a> •
  <a href="#hit-stop">Hit stop</a> •
  <a href="#camera-shake">Camera shake</a> •
  <a href="#hit-reactions">Reactions</a> •
  <a href="#tests">Tests</a> •
  <a href="#türkçe">Türkçe</a>
</p>

A small Unreal Engine 5 plugin for the part of melee combat that players feel before they think about it: **souls-like target lock-on, hit stop, camera shake and hit reactions**. It's C++ with everything exposed to Blueprint, and one call ties it together when a hit lands.

> 🇹🇷 Türkçe açıklama aşağıda: [Türkçe](#türkçe)

A hit that lands with no pause, no camera response and no reaction reads as a miss, even when the damage numbers say otherwise. Getting that right means a handful of small systems that each have a trap or two: lock-on that flips targets when you only meant to nudge the camera, hit stop that freezes the whole world instead of the two fighters, shake that stutters because it's built on random numbers. This plugin is what I wish I'd had when I started on the combat for my own game, TORA. It's written from scratch for this repo.

## What you get

| | |
| --- | --- |
| 🎯 **Lock-on** | Picks the target nearest the middle of the screen, keeps it through short loss of sight, lets go past a set distance, and switches with a stick flick. |
| 🧭 **Lock-on camera** | Turns the controller towards the target at a frame-rate-independent speed and looks down a little more when the target is close. Characters strafe while locked. |
| ⏸️ **Hit stop** | Freezes just the attacker and the victim with `CustomTimeDilation`, then eases them back. Overlapping hits re-freeze instead of stacking. |
| 📷 **Camera shake** | Trauma-based shake on smooth noise, plus a spring "kick" that pushes the view along the blow and settles. One intensity slider for accessibility. |
| 🥊 **Hit reactions** | Front, back, left or right from where the attacker stands, a montage per side, and knockback along the blow. |
| 🎛️ **Profiles** | One data asset per kind of hit: light, heavy, parry, guard break. Designers tune it without touching code. |
| 🔊 **Extras** | Optional rumble, an extra `UCameraShakeBase`, impact sound and a Niagara effect, all from the same profile. |
| 🧪 **Tests** | 47 tests on the math, run by CI with GCC, Clang and MSVC, plus 5 Unreal automation tests. |

<p align="center">
  <img src="assets/architecture.svg" alt="How the pieces fit: ULockOnComponent and ULockOnTargetComponent register with ULockOnSubsystem; a UCombatFeelProfile goes into PlayImpact, which drives UHitStopSubsystem, UCombatCameraModifier and the victim's reaction" width="92%" />
</p>

All the math lives in `Source/CombatFeel/Public/CombatMath/`: plain C++ headers with no engine includes. The Unreal classes are thin layers on top. That's what lets the tests run in CI without an engine install, and it keeps the interesting part easy to read.

## Quick start

**1. Add the plugin.** Clone it into your project's `Plugins` folder and regenerate project files:

```bash
cd YourProject/Plugins
git clone https://github.com/cagatyllc/ue5-combat-feel CombatFeel
```

Then open the project and let the editor build it. It needs a C++ project; a Blueprint-only project can add an empty C++ class once to get one.

**2. Mark the enemies.** Add a **Lock On Target** component to each enemy and attach it where the reticle should sit, usually a chest or spine socket. `Priority` lets a boss win over the grunts around it.

**3. Give the player a lock-on.** Add a **Lock On** component to the player character and bind two inputs:

```cpp
// In your character, with Enhanced Input:
void AMyCharacter::LockOnPressed()
{
    LockOn->ToggleLockOn();
}

void AMyCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Input = Value.Get<FVector2D>();

    // While locked, a stick flick switches targets and the camera stays put.
    if (LockOn->HandleLookInput(Input))
    {
        return;
    }

    AddControllerYawInput(Input.X);
    AddControllerPitchInput(-Input.Y);
}
```

**4. Make it hit hard.** Create a **Combat Feel Profile** data asset (right click > Miscellaneous > Data Asset), fill in what you want, and call `PlayImpact` where your game decides a hit happened:

```cpp
#include "CombatFeelLibrary.h"

void UMyWeaponComponent::OnHitConfirmed(AActor* Victim, const FHitResult& Hit)
{
    UCombatFeelLibrary::PlayImpact(this, HeavyHitProfile, GetOwner(), Victim, Hit);
}
```

In Blueprint it's the **Play Impact** node. `Scale` (under the node's advanced pins) multiplies everything, which is handy for charged attacks and critical hits. The camera modifier adds itself to the player's camera the first time it's needed.

`PlayImpact` isn't replicated. Call it on every machine that should feel the hit, the same way you'd play a hit sound.

## Lock-on

<p align="center">
  <img src="assets/lock-on.svg" alt="Top-down view of six enemies around the player. Each is scored by view angle and distance; Ronin, near the middle of the view, wins. Bandit is behind the player and Monk is too far, so both are skipped." width="92%" />
</p>

Each target gets a score from how close it is to the centre of the view and how near it is, with `DistanceWeight` setting the mix. Anything outside `MaxAngle`, past `MaxDistance` or behind a wall is skipped. The chart above comes straight from the plugin's own scoring code.

Once locked, the lock holds until the target dies, walks past `BreakDistance`, or stays out of sight for longer than `LostSightGrace`. A pillar passing between you for half a second doesn't drop it. When a target dies, the lock moves to the next best one if `bAutoSwitchWhenTargetGone` is on.

Switching uses screen directions. Flick the stick right and it picks the closest target to the right of the current one, inside a 60° cone. The stick has to come back to centre before the next flick counts, and there's a short cooldown, so a held stick doesn't race through every enemy on screen.

Events for your UI: `OnTargetChanged` and `OnLockOnEnded` on the player's component, and `OnLockedOn` / `OnLockReleased` on each target (handy for showing a reticle).

## Hit stop

<p align="center">
  <img src="assets/hit-stop.svg" alt="Chart of an actor's time dilation over 400 ms. A heavy hit holds near zero for 120 ms then eases back over 80 ms. Two light hits: the second re-freezes during the first one's blend out, and the freeze does not stack." width="92%" />
</p>

Hit stop slows the attacker and the victim, not the world. Other enemies keep moving and particles keep flowing, which reads much better than global time dilation in a crowd.

Each request holds the actor at a very low `TimeDilation` for `Duration`, then eases back to normal speed over `BlendOut`. It's timed in real seconds, so it lasts the same at any frame rate and doesn't get stretched by its own slow-down.

When hits overlap, the longer hold and the stronger freeze win. Five fast hits feel like five hits, not one very long pause.

Under **Project Settings > Plugins > Combat Feel** you can switch hit stop off and cap how long one can last.

## Camera shake

<p align="center">
  <img src="assets/camera-shake.svg" alt="Top: trauma jumps up on each hit and falls off linearly; the shake amount is trauma squared. Middle: the resulting yaw offset, smooth rather than jittery. Bottom: the directional kick for three damping values, rising to about 2 degrees and settling." width="92%" />
</p>

Two layers, both on `UCombatCameraModifier`:

- **Trauma shake:** each hit adds trauma, which drains over time. The shake is trauma squared, so small hits barely move the camera and big ones really do. The motion comes from smooth noise, so it wobbles instead of jittering. This is the approach from Squirrel Eiserloh's GDC 2016 talk on camera shake.
- **Directional kick:** a spring that pushes the view along the blow and settles. A hit from the left knocks the camera to the right. `KickDamping` decides whether it bounces once or settles cleanly.

`IntensityScale` scales both, so you can wire it straight to a "camera shake" option in your settings menu. To change the defaults, make a Blueprint subclass and pick it under **Project Settings > Plugins > Combat Feel**.

## Hit reactions

<p align="center">
  <img src="assets/hit-sides.svg" alt="Circle around the victim split into Front, Right, Back and Left. The attacker's position picks one of four montages from the profile." width="92%" />
</p>

`PlayImpact` works out where the attacker stands relative to the victim's facing and plays the matching montage from the profile. Height is ignored, so a jump attack still reads as coming from the front. An empty slot falls back to the front montage, so you can start with one animation and add the rest later. Knockback pushes the victim along the blow with `LaunchCharacter`.

You can also call `GetHitSide` yourself for things like blocking only from the front.

## Settings

| Where | What |
| --- | --- |
| **Lock On** component | Acquire range and angle, line of sight, break distance, camera speed and pitch, strafing, switch threshold and cooldown, inverted switch Y. |
| **Lock On Target** component | Can be targeted, priority. |
| **Combat Feel Profile** | Hit stop for each side, trauma and kick for dealing and taking, rumble, extra shake, sound, Niagara effect, reaction montages, front arc, knockback. |
| **Combat Camera Modifier** | Shake angles and frequency, trauma decay and exponent, kick stiffness and damping, intensity. |
| **Project Settings > Plugins > Combat Feel** | Camera modifier class, hit stop on or off, longest allowed hit stop. |

## Tests

The math is tested on its own with a normal compiler, no Unreal needed:

```bash
cmake -S Tests -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CI runs this on GCC, Clang and MSVC with warnings as errors, and also checks that the `.uplugin` is valid and that the math folder never picks up an engine include.

Inside the editor, the Unreal side has its own automation tests under **CombatFeel** in the Session Frontend, or from the command line:

```bash
UnrealEditor-Cmd YourProject.uproject -ExecCmds="Automation RunTests CombatFeel; Quit" -unattended -nullrhi
```

The charts in this README are drawn from the plugin's own math. `Tests/Samples.cpp` prints the curves, and `scripts/build-assets.mjs` turns them into SVG:

```bash
cmake --build build --target combatfeel_samples
node scripts/build-assets.mjs build/combatfeel_samples
```

## Engine versions

Written for Unreal Engine 5.3 and later. The plugin uses only stable engine APIs (components, world subsystems, camera modifiers, developer settings), so it should carry forward without changes.

## License

[MIT](LICENSE) © 2026 Çağatay Lüleci

---

## Türkçe

Unreal Engine 5 için küçük bir eklenti: yakın dövüşte oyuncunun düşünmeden önce hissettiği kısım. **Souls tarzı hedef kilitleme, vuruş duraklaması (hit stop), kamera sarsıntısı ve vuruş tepkileri.** C++ ile yazıldı, her şey Blueprint'e açık, ve bir vuruş indiğinde tek bir çağrı hepsini birlikte çalıştırıyor.

Duraklaması, kamera tepkisi ve karşı tarafın tepkisi olmayan bir vuruş, hasar sayıları ne derse desin ıska gibi okunur. Bunu doğru yapmak, her birinin bir iki tuzağı olan birkaç küçük sistem demek: kamerayı biraz oynatmak isterken hedef değiştiren kilitleme, sadece iki dövüşçüyü değil bütün dünyayı donduran hit stop, rastgele sayılarla yapıldığı için titreyen sarsıntı. Bu eklenti, kendi oyunum TORA'nın dövüşü üzerinde çalışmaya başladığımda elimde olmasını isteyeceğim şey. Bu depo için sıfırdan yazıldı.

### Neler var

| | |
| --- | --- |
| 🎯 **Kilitleme** | Ekranın ortasına en yakın hedefi seçer, kısa görüş kayıplarında bırakmaz, belli bir mesafeden sonra bırakır, çubuğu bir yöne fiskeleyince hedef değiştirir. |
| 🧭 **Kilitleme kamerası** | Kontrolcüyü kare hızından bağımsız bir hızla hedefe çevirir, hedef yakınken biraz daha aşağı bakar. Kilitliyken karakter yana yürür. |
| ⏸️ **Hit stop** | `CustomTimeDilation` ile sadece saldıranı ve vurulanı dondurur, sonra yumuşakça normale döndürür. Üst üste binen vuruşlar toplanmaz, yeniden dondurur. |
| 📷 **Kamera sarsıntısı** | Pürüzsüz gürültüye dayalı "trauma" sarsıntısı, artı görüşü darbe yönünde itip yerine oturan bir yay. Erişilebilirlik için tek bir şiddet ayarı. |
| 🥊 **Vuruş tepkileri** | Saldıranın durduğu yere göre ön, arka, sol veya sağ, her yön için bir montaj, darbe yönünde geri itme. |
| 🎛️ **Profiller** | Her vuruş türü için bir data asset: hafif, ağır, parry, savunma kırma. Tasarımcılar koda dokunmadan ayarlar. |
| 🔊 **Ekstralar** | İsteğe bağlı titreşim, ek bir `UCameraShakeBase`, çarpma sesi ve Niagara efekti, hepsi aynı profilden. |
| 🧪 **Testler** | Matematik için 47 test, CI'da GCC, Clang ve MSVC ile çalışıyor. Ayrıca 5 Unreal otomasyon testi. |

Bütün matematik `Source/CombatFeel/Public/CombatMath/` altında: motor bağımlılığı olmayan düz C++ başlık dosyaları. Unreal sınıfları bunun üstünde ince katmanlar. Testlerin CI'da motor kurmadan çalışabilmesi bu sayede.

### Hızlı başlangıç

1. **Eklentiyi ekle:** Projenin `Plugins` klasörüne `CombatFeel` adıyla klonla, projeyi aç ve editörün derlemesine izin ver. C++ projesi gerekir; sadece Blueprint olan bir projede bir kez boş bir C++ sınıfı eklemek yeterli.
2. **Düşmanları işaretle:** Her düşmana **Lock On Target** bileşeni ekle ve nişangahın duracağı yere, genelde göğüs veya omurga soketine bağla. `Priority` ile boss etrafındaki sıradan düşmanlara karşı öne geçer.
3. **Oyuncuya kilitleme ver:** Oyuncu karakterine **Lock On** bileşeni ekle. Kilit tuşunu `ToggleLockOn`'a bağla, bakış girdisini önce `HandleLookInput`'tan geçir: `true` dönerse girdi hedef değiştirmek için kullanıldı demektir, kamerayı çevirme.
4. **Vuruşu hissettir:** Bir **Combat Feel Profile** data asset'i oluştur ve oyunun bir vuruşun indiğine karar verdiği yerde `PlayImpact`'i çağır. Blueprint'te **Play Impact** düğümü. `Scale` her şeyi çarpar, şarjlı saldırılar ve kritik vuruşlar için kullanışlı.

`PlayImpact` replike edilmez. Vuruşu hissetmesi gereken her makinede, vuruş sesini çalar gibi çağır.

### Kilitleme

Her hedef, görüşün ortasına ne kadar yakın olduğuna ve ne kadar uzakta olduğuna göre puan alır; karışımı `DistanceWeight` belirler. `MaxAngle` dışında, `MaxDistance` ötesinde veya duvar arkasında kalanlar atlanır. Kilit, hedef ölene, `BreakDistance`'ı geçene ya da `LostSightGrace`'ten uzun süre görünmez kalana kadar sürer. Hedef değiştirmek için çubuk bir yöne fiskelenir; bir sonraki fiske sayılmadan önce çubuğun ortaya dönmesi gerekir.

### Hit stop

Dünyayı değil, saldıranı ve vurulanı yavaşlatır. Diğer düşmanlar hareket etmeye, parçacıklar akmaya devam eder. Gerçek zamanla ölçülür, yani her kare hızında aynı sürer. Vuruşlar üst üste binerse uzun olan duraklama ve güçlü olan donma kazanır, toplanmaz. **Project Settings > Plugins > Combat Feel** altından kapatılabilir ve en uzun süresi sınırlanabilir.

### Kamera sarsıntısı

Her vuruş "trauma" ekler, trauma zamanla azalır. Sarsıntı traumanın karesi kadardır; küçük vuruşlar kamerayı zor kıpırdatır, büyükler gerçekten sarsar. Hareket pürüzsüz gürültüden gelir, titremez, salınır. Buna ek olarak bir yay, görüşü darbe yönünde itip yerine oturtur. `IntensityScale`'i ayarlar menüsündeki "kamera sarsıntısı" seçeneğine doğrudan bağlayabilirsin.

### Vuruş tepkileri

`PlayImpact`, saldıranın vurulanın baktığı yöne göre nerede durduğunu bulur ve profildeki uygun montajı oynatır. Yükseklik hesaba katılmaz. Boş bir yön ön montaja düşer, yani tek animasyonla başlayıp gerisini sonra ekleyebilirsin.

### Testler

Matematik, Unreal olmadan normal bir derleyiciyle test edilir:

```bash
cmake -S Tests -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Unreal tarafının otomasyon testleri Session Frontend'de **CombatFeel** altında. README'deki grafikler eklentinin kendi matematiğinden çiziliyor.

### Motor sürümleri

Unreal Engine 5.3 ve sonrası için yazıldı.

### Lisans

[MIT](LICENSE) © 2026 Çağatay Lüleci
