#ifndef PANTALLAS_H
#define PANTALLAS_H

/* Estados de pantalla */
#define PANT_LOGIN 0
#define PANT_REGISTRO 1
#define PANT_CLIENTE_CARROS 2
#define PANT_FORM_CARRO 3
#define PANT_SINTOMAS 4
#define PANT_RESULTADO 5
#define PANT_MECANICO_PANEL 6
#define PANT_MECANICO_DETALLE 7

/* Inicializa el estado de la interfaz y genera diagnosticos demo iniciales */
void pantallas_inicializar(void);

/* Actualiza y dibuja la pantalla activa */
void pantallas_actualizar_y_dibujar(int ancho, int alto);

#endif
