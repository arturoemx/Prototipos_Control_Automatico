import tkinter as tk
import serial
import time
import threading
# Configuramos la comunicación en serie
try:
    arduino = serial.Serial(port='/dev/ttyACM0', baudrate=115200, timeout=0.1)
    time.sleep(2)                                                                                                                       # Pausa de seguridad para que Arduino se reinicie correctamente
    print("Conectado con éxito al Arduino.")
except Exception as e:
    print(f"Error al conectar: {e}")
    arduino = None
    
ultimo_valor = -1

def enviar_valor(valor):
    global ultimo_valor
    val_int = int(float(valor))
    # Evita enviar mensajes repetidos si el valor no ha cambiado
    if val_int != ultimo_valor and arduino and arduino.is_open:
        mensaje = f"{val_int}\n"
        arduino.write(mensaje.encode('utf-8'))
        ultimo_valor = val_int

# Hilo secundario para descartar datos entrantes y evitar que el buffer se llene
def vaciar_buffer():
    while arduino and arduino.is_open:
        try:
            if arduino.in_waiting > 0:
                arduino.readline()  # Lee y descarta las líneas completas sin vaciar el bus bruscamente
            time.sleep(0.01)
        except Exception:
            break

# Iniciar hilo de limpieza de buffer
if arduino and arduino.is_open:
    hilo = threading.Thread(target=vaciar_buffer, daemon=True)
    hilo.start()
# Crear la ventana principal de la interfaz
ventana = tk.Tk()
ventana.title("Potenciómetro Digital")
ventana.geometry("300x250")

# Etiqueta de título
etiqueta = tk.Label(ventana, text="Control de Velocidad", font=("Arial", 14))
etiqueta.pack(pady=20)

# Control deslizante de 0 a 220 (Velocidad en RPM)
potenciometro = tk.Scale(
    ventana, 
    from_=0,      # Valor mínimo
    to=220,        # Valor Máximo
    orient=tk.HORIZONTAL, 
    length=150,
    command=enviar_valor # Llama a la función automáticamente al moverlo
)
potenciometro.pack()

# Ejecutar la aplicación gráfica
ventana.mainloop()

# Cerrar el puerto serie de forma limpia al cerrar la ventana
if arduino and arduino.is_open:
    arduino.close()
