# Informe de Análisis Técnico: Proyecto Worms

## 1. Resumen Ejecutivo y Contexto
El proyecto es una implementación inspirada en el clásico videojuego multijugador por turnos **Worms** (desarrollado para la materia *Taller de Programación I - Cátedra Veiga, FIUBA*).

Está construido en **C++17** y se compone de tres ejecutables principales:
1. **`server`**: Servidor multihilo authoritative que gestiona salas/lobbies, simula el mundo con Box2D, ejecuta la lógica de turnos y difunde el estado del juego sobre TCP a la frecuencia de simulación configurada (60 FPS en `resources/game_config.yml`).
2. **`client`**: Cliente gráfico basado en SDL2 y SDL2pp, con renderizado de sprites y animaciones, control de cámara libre o centrada, reproducción de sonido/música y un HUD de pantalla.
3. **`editor`**: Editor gráfico de niveles independiente que permite agregar, ubicar y rotar vigas (cortas y largas) y definir puntos de aparición (*spawn points*), serializando los escenarios a archivos `.yml` mediante yaml-cpp.

---

## 2. Diagrama de Arquitectura y Flujo de Datos

```mermaid
flowchart TD
    subgraph Client["Cliente (SDL2 / SDL2pp)"]
        UI["Main Thread: SDL Event Loop + WorldView Render (60 FPS)"]
        CQ["sender_queue (Queue<Command>)"]
        CS["ClientSenderThread"]
        CR["ClientReceiverThread"]
        RQ["receiver_queue (Queue<GameState>)"]
        
        UI -->|Push inputs| CQ
        CQ -->|Pop bloqueante| CS
        CR -->|Push GameState| RQ
        RQ -->|Pop no-bloqueante (pop_last_one)| UI
    end

    subgraph Network["Red (TCP / Socket)"]
        CS -->|Comandos binarios| SktC2S["Socket (Client -> Server)"]
        SktS2C["Socket (Server -> Client)"] -->|GameStates binarios| CR
    end

    subgraph Server["Servidor"]
        SktC2S --> SR["ServerReceiver"]
        SR -->|try_push runnable_command| GMQ["GameManager commands Queue"]
        
        subgraph GameThread["GameManager Thread (60 FPS)"]
            GMQ -->|Execute| Loop["ConstantRateLoop (execute_frame)"]
            Loop --> Sim["ServerGame::update()\n- World::step(Box2D)\n- TurnManager::update()\n- Explosions / Rays"]
            Sim --> BC["Broadcaster"]
        end
        
        BC -->|Push GameState a cada jugador| SSQ["Sender Queue (por cliente)"]
        SSQ --> SS["ServerSenderThread"]
        SS --> SktS2C
    end
```

---

## 3. Módulos y Componentes Detallados

### 3.1. Infraestructura Común (`/src/common/`)
* **Sockets y Red ([`Socket`](../src/common/lib/socket.h), [`Resolver`](../src/common/lib/resolver.h))**: Wrapper RAII sobre sockets POSIX (`socket`, `bind`, `listen`, `accept`, `connect`, `sendall`, `recvall`, `shutdown`).
* **Concurrencia ([`Thread`](../src/common/lib/thread.h), [`Queue`](../src/common/lib/queue.h))**: Cola bloqueante multiproductor-multiconsumidor (MPMC) protegida con `std::mutex` y `std::condition_variable`, soportando cierre coordinado (`ClosedQueue`).
* **Loop a Tasa Constante ([`ConstantRateLoop`](../src/common/constant_rate_loop.h))**: Mantiene la frecuencia configurada compensando desviaciones temporales.
* **Estado del Juego ([`GameState`](../src/common/game_state.h))**: Estructura transferible que empaqueta gusanos, proyectiles/cuerpos dinámicos y explosiones, además de los colores de jugadores, el ID del turno actual, el tiempo restante del turno y el tiempo de gracia post ataque. Dispone de serialización y deserialización binaria.
* **Comandos ([`Command`](../src/common/commands/command.h))**: Jerarquía de acciones serializables (`StartMoving`, `StopMoving`, `Jump`, `StartAiming`, `StopAiming`, `ChargingAttack`, `Attacking`, `ChangeWeapon`, `CreateGame`, `JoinGame`, `StartGame`, etc.).

---

### 3.2. Servidor (`/src/server/`)

#### Ciclo de Vida y Manejo de Conexiones
1. [`Server`](../src/server/server_server.h) inicializa el socket pasivo y lanza [`Accept`](../src/server/comm/server_accept_thread.h).
2. Cada conexión aceptada crea un [`ClientManager`](../src/server/comm/client_manager_thread.h):
   * En fase de Lobby atiende comandos como `CreateGame` (eligiendo nivel) o `JoinGame`.
   * Al iniciar la partida, envía la definición del escenario al cliente (`send_world`), lanza [`ServerSenderThread`](../src/server/comm/server_sender_thread.h) y convierte su propio hilo en el receptor continuo de comandos de juego ([`ServerReceiver`](../src/server/comm/server_receiver.h)).
3. [`GamesHandler`](../src/server/game/server_games_handler.h) centraliza las partidas en ejecución, recolecta hilos y partidas finalizadas (`reap_dead()`).

#### Lógica del Juego y Simulación Física
* [`GameManager`](../src/server/game/game_manager.h) ejecuta el bucle de juego independiente a la frecuencia configurada:
  * Vacía la cola de comandos entrantes y los ejecuta polimórficamente sobre [`Game`](../src/server/game/server_game.h).
  * Avanza un paso de simulación (`Game::update()`).
  * Genera el nuevo [`GameState`](../src/server/game/server_game.cpp) y lo difunde a todos los jugadores mediante [`Broadcaster`](../src/server/comm/broadcaster.h).

* [`TurnManager`](../src/server/game/turn_manager.h):
  * Maneja turnos temporizados según la configuración (45 segundos en `resources/game_config.yml`).
  * Rotación round-robin entre los jugadores vivos. Cada jugador alterna entre sus gusanos vivos ([`Player::advance_worm()`](../src/server/game/server_player.h)).
  * Condición de fin de turno: el turno finaliza al expirar el tiempo o cuando se cumplen las condiciones de ataque/daño y reposo del mundo físico (`World::are_all_bodies_at_rest()` en [`server_world.cpp`](../src/server/world/server_world.cpp)).

* **Motor Físico y Cuerpos ([`World`](../src/server/world/server_world.h), Box2D)**:
  * [`Body`](../src/server/bodies/body.h): Clase base que asocia un `b2Body` y `UserData`, gestionando colisiones con patrón Double Dispatch (`start_contact_with_worm`, `start_contact_with_beam`, etc.).
  * [`WormBody`](../src/server/bodies/worm_body.h): Gusano dinámico con restricción de rotación, sensor en los pies para detección de suelo/vigas, cálculo de daño por caída y estados de movimiento/ataque.
  * [`BeamBody`](../src/server/bodies/beam_body.h): Vigas estáticas cortas y largas con ángulos variables.
  * [`Explodable`](../src/server/bodies/explodable.h), [`MissileBody`](../src/server/bodies/missile_body.h) y [`GrenadeBody`](../src/server/bodies/grenade_body.h): Proyectiles dinámicos; los misiles explotan al colisionar y las granadas también cuentan con detonación temporizada.
  * [`WaterBody`](../src/server/bodies/water_body.h): Franja inferior de agua estática; el contacto con un gusano aplica daño letal instantáneo.

* **Sistema de Explosiones y Ray Casting ([`Explosion`](../src/server/world/server_explosion.h))**:
  * Realiza un barrido radial con múltiples rayos (`NUM_RAYS`) mediante `b2World::RayCast`.
  * Calcula la oclusión por vigas/paredes y el punto más cercano de impacto en cada cuerpo.
  * Determina vector de impulso resultante hacia los cuerpos afectados y aplica daño inversamente proporcional a la distancia del epicentro.

---

### 3.3. Cliente (`../src/client/`)
* **Lobby inicial ([`Lobby`](../src/client/client_lobby.h))**: Menú por consola para elegir crear o unirse a una sala, listando los mapas disponibles.
* **Modelo Concurrente**:
  * **Hilo Principal**: Maneja eventos de teclado/mouse SDL, renderiza a 60 FPS y extrae el último `GameState` disponible mediante `pop_last_one()`.
  * **[`ClientSenderThread`](../src/client/comm/client_sender_thread.h)**: Envía los comandos encolados de manera asíncrona hacia el socket.
  * **[`ClientReceiverThread`](../src/client/comm/client_receiver_thread.h)**: Recibe continuamente los `GameState` desde el servidor y los deposita en la cola.
* **Renderizado y Recursos**:
  * [`ResourcePool`](../src/client/client_resource_pool.h): Carga y cachea texturas de sprites, fuentes TTF y pistas de audio.
  * [`WorldView`](../src/client/view/client_worldview.h): Renderiza el mundo y coordina sus elementos espaciales en coordenadas de pantalla.
  * [`InterfaceView`](../src/client/view/client_interface_view.h): Renderiza elementos de HUD en espacio de pantalla, como las armas, los temporizadores y las barras de vida de equipos.
  * [`Camera`](../src/client/view/client_camera.h): Soporta seguimiento del gusano activo del turno y modo libre.
* **Datos de equipo y HUD**: el servidor asigna el color del equipo y lo incluye en `GameState`; el cliente usa ese color para la vida del gusano. El cliente conserva una línea de base de vida inicial y calcula las barras conjuntas a partir de los gusanos del estado actual.

---

### 3.4. Editor de Niveles (`../level_editor/`)
* Permite crear escenarios interactivos desde cero o modificar existentes.
* Controles:
  * `s + click izquierdo`: Agrega viga corta.
  * `l + click izquierdo`: Agrega viga larga.
  * `w + click izquierdo`: Agrega punto de spawn.
  * `z`: Deshace la última viga.
  * `x`: Deshace el último spawn point.
* [`FileEditor`](../level_editor/file_editor.h): Almacena y recupera los niveles en formato YAML compatible con el lector del servidor.

---

## 4. Hallazgos Técnicos y Áreas Notables de Mejora

Las observaciones de esta sección se contrastaron con el código actual. El documento de notas separado es [`Cosas a corregir.md`](./Cosas%20a%20corregir.md); sus puntos son una lista de trabajo, no necesariamente defectos vigentes.

1. **Eliminación de proyectiles en el cliente — problema confirmado**:
   * En [`WorldView::update`](../src/client/view/client_worldview.cpp), se borra una entrada de `explodables` dentro de un bucle range-for que está iterando ese mismo mapa. La invalidación del iterador puede producir comportamiento indefinido. Si se trabaja en esa zona, conviene iterar con iterador explícito y usar el iterador devuelto por `erase`.
2. **Colisión del misil — riesgo por verificar**:
   * [`Body`](../src/server/bodies/body.cpp) no activa `bodyDef.bullet` para los cuerpos Box2D. Además, [`MissileCallback`](../src/server/world/trajectory_missile_callback.cpp), usado durante el cálculo del punto de aparición en [`ServerBazooka::attack`](../src/server/game/weapons/server_bazooka.cpp), solo considera vigas. El misil sí tiene manejadores de contacto con gusanos y vigas, pero el posible tunneling o solapamiento inicial debe reproducirse antes de declararlo un bug.
3. **Intensidad de explosión de granada — observación anterior obsoleta**:
   * `World::update_explodables()` pasa la carga al método de explosión común, pero [`GrenadeBody::intialize_explosion`](../src/server/bodies/grenade_body.cpp) no la utiliza: construye la explosión con la intensidad configurada para granadas. Por lo tanto, el hallazgo anterior de que una carga baja reduce la intensidad de la granada no coincide con la implementación actual.
4. **Callback del bate — observación anterior obsoleta**:
   * [`BaseballBatCallback`](../src/server/world/baseball_bat_callback.cpp) recopila cuerpos, puntos y direcciones de impacto; [`ServerBat`](../src/server/game/weapons/server_bat.cpp) aplica el impulso y el daño después del raycast.
5. **Downcasts en `RunnableCommandGame` — oportunidad de refactor, no bug demostrado**:
   * Algunos comandos concretos se recuperan desde el puntero base mediante `reinterpret_cast`. Esto depende de que cada runnable siempre construya el tipo de comando esperado. Si se refactoriza, conviene expresar esa relación con tipos/virtuales de forma segura, pero no es necesario tratarlo como un defecto confirmado sin evidencia adicional.
