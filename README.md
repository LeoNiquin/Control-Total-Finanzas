# Control Total – Finanzas

Aplicación personal de finanzas, optimizada para iPhone y navegadores móviles.

## Funciones
- Registro de ingresos y gastos en soles peruanos.
- Categorías, notas y filtros por mes.
- Control de deudas, cuentas por cobrar y abonos parciales.
- Cierre de caja manual con historial.
- Respaldo automático local de movimientos, deudas, abonos y cierres.
- Conserva hasta 20 instantáneas automáticas en el almacenamiento local del navegador.
- Exportación e importación de un archivo JSON para trasladar o recuperar los datos.
- Exportación CSV de movimientos.
- Respaldo privado en Firebase con autenticación anónima.
- Vinculación entre APK y web mediante código privado aleatorio de 128 bits.
- Sincronización compartida de ingresos, gastos, deudas, abonos y cierres, combinando los registros locales al vincular.
- PWA con caché básica para uso sin conexión.

## Instalar en iPhone
1. Abre la dirección publicada de GitHub Pages en **Safari**.
2. Pulsa el botón **Compartir**.
3. Selecciona **Añadir a pantalla de inicio**.
4. Confirma con **Añadir**. Abre Control Total desde el nuevo icono.

## Vincular APK y web
1. Publica las reglas actualizadas de `firestore.rules` en Firebase Console → Firestore Database → Rules → Publish.
2. Abre Control Total en el dispositivo que ya contiene los datos que quieres compartir y entra a **Respaldo**.
3. Pulsa **Crear código para vincular** y copia el código privado.
4. En el otro dispositivo, abre **Respaldo**, pega el mismo código y pulsa **Vincular con este código**.
5. Al vincular, la aplicación combina los movimientos, cierres y deudas que existan en ambos dispositivos. Mantén el código en privado: funciona como una llave de acceso al espacio compartido.

La autenticación sigue siendo anónima; no se pide correo ni contraseña. Los espacios privados originales por dispositivo se mantienen en Firebase. La sincronización compartida comienza cuando ambos dispositivos usan el mismo código.

## Privacidad y límites del respaldo
Los datos también se conservan localmente en cada dispositivo. El respaldo automático local ayuda a recuperar versiones dentro del mismo almacenamiento, pero no sustituye la copia descargable. Para proteger los datos fuera del dispositivo, usa **Descargar respaldo** y guarda el archivo en un lugar seguro; después usa **Importar respaldo** cuando sea necesario.

## Publicar
GitHub Pages: Settings → Pages → Deploy from a branch → `main` → `/ (root)`.
