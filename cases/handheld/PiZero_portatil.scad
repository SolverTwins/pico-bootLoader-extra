/* Consola plegable para Waveshare RP2350-PiZero (medidas en mm)
 * Version estrecha y baja. De abajo arriba: bateria, bandeja con la placa y el LOLIN D32,
 * cubierta con altavoz y amplificador, y tapa con la pantalla roja de 2,8" ILI9341.
 * Mide tus piezas con un calibre y corrige aqui lo que no coincida.
 */
/* [Que se ve] */
pieza = "abierta"; // [abierta, cerrada, piezas, interior, base, bandeja, cubierta, tapa, marco, plantilla]
angulo = 115;      // apertura de la tapa en la vista "abierta"
con_componentes = true;

/* [Pantalla: MIDELA] */
pcb_l = 86;        // largo de la placa roja
pcb_a = 50;        // ancho
pcb_g = 1.6;       // grueso
vidrio = 4.0;      // de la cara de la placa roja al frente del cristal
vista_l = 60;      // hueco de la ventana (la imagen mide 57,6 x 43,2)
vista_a = 45.6;
vista_c = 36.4;    // del borde SIN pines al centro de la imagen
agujero_x = 79.08; // del borde SIN pines a los agujeros del lado de los pines
agujero_y = 44;    // separacion entre los dos agujeros

/* [Bateria y altavoz] */
bat_l = 80; bat_a = 50; bat_g = 6;
bat_alto = 7;      // alto del sitio de la bateria: deja 1 mm de aire por lo menos
altavoz = "caja";  // [caja, redondo]  caja: 25 x 35 x 6 (2535, 8 ohmios 2 W); redondo: de 28, o de 30 x 20
cajita = altavoz == "caja";
alt_l = cajita ? 35.6 : 30.6; alt_a = cajita ? 25.6 : 28.8; // hueco del altavoz
alt_h = cajita ? 6 : 12;    // alto del altavoz: hasta 7 el de caja, hasta 14 el redondo

/* [Interruptor de balancin KCD11] */
int_a = 13.6; int_h = 8.8;

/* [Caja] */
ancho = 96; fondo = 72;
alto_base = 27;    // con los pines usados doblados 90 grados
alto_tapa = 14.8;
pared = 2.5; suelo = 2; placa = 2; holgura = 0.3;
radio = 5;

/* [Oculto] */
$fn = 48;
ix = ancho/2 - pared; iy = fondo/2 - pared; // media medida interior
eje_y = fondo/2 + 5.2; r_eje = 4.4;
torre = 2;                                  // placas a esta altura de la bandeja
z_ban = suelo + bat_alto; g_ban = 1;        // bandeja
z_pl = z_ban + g_ban + torre;               // cara de abajo de las placas
pz_x = ix - 1 - 65; pz_y = iy - 1 - 30;     // PiZero (65 x 30), conectores hacia atras
d32_x = -ix + 1; d32_y = -iy + 2;           // D32 (57 x 25,4), USB a la izquierda
alt_x = cajita ? 25.8 : 27.5; alt_y = cajita ? -12.6 : -14;
amp_x = -33; amp_y = 14;
bis = ix - 9.7;                             // centro de cada bisagra
pan_x = -ix + 3.4;                          // borde izquierdo de la pantalla
esq = [for (x = [-1, 1], y = [-1, 1]) [x*(ix - 4), y*(iy - 4)]];

module redondo(a, f, h, r) linear_extrude(h) offset(r) square([a - 2*r, f - 2*r], center = true);

/* Caja abierta por arriba, con apoyos en las esquinas para la placa que la cierra */
module cubo(h, esq = esq) {
    difference() {
        redondo(ancho, fondo, h, radio);
        translate([0, 0, min(suelo, h/8)]) redondo(ancho - 2*pared, fondo - 2*pared, h, radio - pared);
    }
    intersection() {
        redondo(ancho, fondo, h, radio);
        for (p = esq) difference() {
            hull() {
                translate([p.x, p.y, h - placa - 6]) cylinder(d = 8, h = 6);
                translate([p.x + sign(p.x)*7, p.y + sign(p.y)*7, max(suelo, h - placa - 16)]) cylinder(d = 8, h = 1);
            }
            translate([p.x, p.y, h - placa - 9]) cylinder(d = 2.7, h = 20);
        }
    }
}

module placa_lisa(esq = esq) difference() {
    redondo(ancho - 2*pared - 2*holgura, fondo - 2*pared - 2*holgura, placa, radio - pared - holgura);
    for (p = esq) translate([p.x, p.y, -1]) { cylinder(d = 3.4, h = 9); translate([0, 0, 1 + placa - 1.7]) cylinder(d1 = 3.4, d2 = 6.8, h = 1.71); }
}

/* Un nudillo de la bisagra, de largo l, centrado en x */
module nudillo(x, l, h) difference() {
    hull() {
        translate([x - l/2, eje_y, h]) rotate([0, 90, 0]) cylinder(r = r_eje, h = l);
        translate([x - l/2, fondo/2 - 1, h - 8]) cube([l, 0.9, 6]);
    }
    translate([x - l/2 - 1, eje_y, h]) rotate([0, 90, 0]) cylinder(d = 3.3, h = l + 2);
}

ap_x = [-32, 30];
// En la base solo dos esquinas llevan apoyo: las otras dos taparian la entrada de las placas
esq_b = [[-(ix - 4), iy - 4], [ix - 4, -(iy - 4)]];
lat = [[8, -1], [19.7, 1]]; // y dos tornillos de lado, delante y detras
module base() difference() {
    union() {
        cubo(alto_base, esq_b);
        for (s = [-1, 1]) for (d = [-8.3, 8.3]) nudillo(s*bis + d, 5, alto_base);
        // apoyos de la bandeja, fuera del sitio de la bateria
        for (x = ap_x, s = [-1, 1]) translate([x - 4, s > 0 ? iy - 6.2 : -iy - 0.2, suelo - 0.1]) cube([8, 6.4, bat_alto + 0.1]);
        // bordes bajos para la bateria
        for (x = [-15, 15], s = [-1, 1]) translate([x - 6, s*(bat_a/2 + 1.4) - 0.7, suelo - 0.1]) cube([12, 1.4, 4]);
    }
    // dos tornillos sujetan la bandeja: atras a la izquierda y delante a la derecha
    for (p = [[ap_x[0], 1], [ap_x[1], -1]]) translate([p.x, p.y*(iy - 3.2), suelo + 0.6]) cylinder(d = 2.6, h = 30);
    // conectores de la PiZero, detras
    translate([pz_x + 4, iy - 1, z_pl - 0.3]) cube([58, 9, 7.4]);
    // microSD, a la derecha
    translate([ix - 1, pz_y + 5, z_pl]) cube([9, 20, 6]);
    // micro USB del D32, a la izquierda
    translate([-ancho/2 - 1, d32_y + 25.4/2 - 7, z_pl - 0.5]) cube([9, 14, 9]);
    // interruptor, a la izquierda
    translate([-ancho/2 - 1, 17 - int_a/2, z_pl]) cube([9, int_a, int_h]);
    // paso de los cables a la tapa
    translate([-14, iy - 1, alto_base - placa - 4.8]) cube([28, 9, 4.2]);
    for (p = lat) translate([p.x, p.y*fondo/2, alto_base - placa - 4]) rotate([90, 0, 0]) cylinder(d = 3.4, h = 9, center = true);
    hueco_tuercas(alto_base);
}

/* La bandeja separa la bateria de las placas: no la atraviesa ningun tornillo. La PiZero entra en
 * cuatro pitones que se remachan con el soldador */
module bandeja() difference() {
    union() {
        difference() {
            redondo(ancho - 2*pared - 0.8, fondo - 2*pared - 0.8, g_ban, radio - pared);
            for (p = esq_b) translate([p.x, p.y, -1]) cylinder(r = 7, h = 9);
        }
        for (x = [3.5, 61.5], y = [3.5, 26.5]) translate([pz_x + x, pz_y + y, 0.1]) { cylinder(d = 5.4, h = g_ban + torre - 0.1); cylinder(d = 2.3, h = g_ban + torre + 3); }
        for (x = [0, 1], y = [0, 1]) translate([d32_x + x*57, d32_y + y*25.4, 0]) mirror([x, 0, 0]) mirror([0, y, 0]) {
            translate([-0.5, -0.9, 0]) cube([5, 4, g_ban + torre]);
            difference() { translate([-0.5, -0.9, 0]) cube([6, 6, g_ban + torre + 2]); translate([-0.2, -0.3, g_ban + torre]) cube(20); translate([4.5, 3.1, -1]) cube(20); }
        }
    }
    for (p = [[ap_x[0], 1], [ap_x[1], -1]]) translate([p.x, p.y*(iy - 3.2), -1]) cylinder(d = 3.4, h = 9);
    // paso del cable de la bateria
    translate([-40, 1, -1]) cube([14, 10, 9]);
}

/* tuerca autoblocante M3 por fuera, cabeza del tornillo por dentro */
module hueco_tuercas(h) for (s = [-1, 1]) translate([s*(bis + 10.8) - (s > 0 ? 2.2 : 0.8), eje_y, h]) rotate([0, 90, 0]) cylinder(d = 6.5, h = 3, $fn = 6);

module cubierta() {
    // tacos para los tornillos de lado
    for (p = lat) difference() {
        translate([p.x - 4, p.y > 0 ? iy - 6.8 : -iy + 0.3, -7]) cube([8, 6.5, 7.1]);
        translate([p.x, p.y*(iy + 0.1), -4]) rotate([p.y*90, 0, 0]) cylinder(d = 2.6, h = 6);
    }
    difference() {
        placa_lisa(esq_b);
        // rejilla del altavoz
        if (cajita) { translate([alt_x, alt_y, -1]) for (i = [-3:3], j = [-2:2]) if (abs(i) + abs(j) < 5) translate([i*4.2, j*4.2, 0]) cylinder(d = 2.4, h = 9, $fn = 16); }
        else translate([alt_x, alt_y, -1]) for (r = [0:4.5:9]) for (a = [0:360/max(1, floor(r*1.3)):359]) rotate(a) translate([r, 0, 0]) cylinder(d = 2.4, h = 9, $fn = 16);
    }
    // aro del altavoz y marco del amplificador, por debajo
    difference() { translate([alt_x - alt_l/2 - 1.4, alt_y - alt_a/2 - 1.4, -4]) cube([alt_l + 2.8, alt_a + 2.8, 4.1]); translate([alt_x - alt_l/2, alt_y - alt_a/2, -5]) cube([alt_l, alt_a, 6]); translate([ix - 4, -iy + 4, -5]) cylinder(r = 4.7, h = 5.01);
        if (cajita) translate([alt_x - alt_l/2 - 3, alt_y - 4, -5]) cube([4, 8, 5.01]); } // salida del cable
    translate([amp_x, amp_y, -2]) difference() { translate([-12, -11.5, 0]) cube([24, 23, 2.1]); translate([-10.2, -9.7, -1]) cube([20.4, 19.4, 4]); translate([-6, -20, -1]) cube([12, 40, 4]); }
}

module tapa() difference() {
    union() {
        cubo(alto_tapa);
        for (s = [-1, 1]) nudillo(s*bis, 11, alto_tapa);
    }
    translate([-14, iy - 1, 3.5]) cube([28, 9, 7]);
    // para abrirla con el dedo
    translate([0, -fondo/2 - 9.5, alto_tapa]) rotate([0, 0, 0]) cylinder(r = 11, h = 6, center = true);
}

/* Visto por delante, con la ventana hacia arriba en z = placa */
module sujecion() {
    // lado de los pines: dos torres con tornillo M3x6
    for (s = [-1, 1]) translate([pan_x + agujero_x, s*agujero_y/2, -vidrio]) cylinder(d = 5.8, h = vidrio + 0.1);
    // lado contrario: la placa entra bajo dos ganchos
    for (s = [-1, 1]) translate([pan_x - 2.9, s*17 - 5, -vidrio - pcb_g - 2]) {
        cube([2.4, 10, vidrio + pcb_g + 2.1]);
        cube([4.3, 10, 1.6]);
    }
}
module ventana() {
    xc = pan_x + vista_c;
    hull() {
        translate([xc - vista_l/2, -vista_a/2, -0.01]) cube([vista_l, vista_a, 0.8]);
        translate([xc - vista_l/2 - 1.6, -vista_a/2 - 1.6, placa]) cube([vista_l + 3.2, vista_a + 3.2, 0.1]);
    }
    for (s = [-1, 1]) translate([pan_x + agujero_x, s*agujero_y/2, -vidrio - 1]) cylinder(d = 2.6, h = vidrio + 1 + placa - 0.8);
}
module marco() difference() { union() { placa_lisa(); sujecion(); } ventana(); }

/* Prueba rapida: solo el trozo que toca la pantalla */
module plantilla() difference() {
    union() {
        translate([pan_x - 3.5, -28, 0]) cube([pcb_l + 5, 56, placa]);
        sujecion();
    }
    ventana();
}

/* --- componentes, solo para ver --- */
module comp_base() {
    color("#c9c9d2") translate([-bat_l/2, -bat_a/2, suelo + 0.05]) cube([bat_l, bat_a, bat_g]);
    color("#2f80e0") translate([pz_x, pz_y, z_pl + 0.02]) difference() { cube([65, 30, 1.6]); for (x = [3.5, 61.5], y = [3.5, 26.5]) translate([x, y, -1]) cylinder(d = 2.75, h = 9); }
    color("#222") translate([pz_x + 7, pz_y + 1, z_pl + 1.6]) cube([50.8, 5.1, 11]);
    color("#222") translate([pz_x + 7, pz_y + 6, z_pl + 4.2]) cube([36, 16, 5.6]); // Dupont tumbados
    color("#ccc") for (x = [12.4, 41.4, 54]) translate([pz_x + 65 - x - 4.5, pz_y + 24, z_pl + 1.6]) cube([9, 7, 3.2]);
    color("#ddd") translate([pz_x + 51, pz_y + 7, z_pl + 1.6]) cube([14, 14, 1.5]);
    color("#3f62c8") translate([d32_x, d32_y, z_pl + 0.02]) cube([57, 25.4, 1.6]);
    color("#bbb") translate([d32_x + 31, d32_y + 4, z_pl + 1.6]) cube([25, 18, 3]);
    color("#444") translate([alt_x, alt_y, alto_base - placa - alt_h - 0.05]) if (cajita) translate([-17.5, -12.5, 0]) cube([35, 25, alt_h]); else { cylinder(d = 20, h = alt_h - 4); translate([0, 0, alt_h - 4]) cylinder(d = 28, h = 4); }
    color("#7a3fa0") translate([amp_x - 9.7, amp_y - 8.9, alto_base - placa - 1.65]) cube([19.4, 17.8, 1.6]);
    color("#111") translate([-ancho/2 - 1.5, 10, z_pl - 0.6]) cube([1.5, 14, 10]);
    color("#111") translate([-ancho/2, 17 - 6.5, z_pl + 0.3]) cube([22, 13, 8.2]);
}
module comp_pantalla() {
    color("#c62828") translate([pan_x, -pcb_a/2, -vidrio - pcb_g]) cube([pcb_l, pcb_a, pcb_g]);
    color("#2b2b30") translate([pan_x + 4.9, -pcb_a/2, -vidrio]) cube([69.2, pcb_a, vidrio - 0.05]);
    color("#3f7fd0") translate([pan_x + vista_c - 28.8, -21.6, -0.05]) cube([57.6, 43.2, 0.1]);
    color("#222") translate([pan_x + pcb_l - 18, -17.8, -vidrio - pcb_g - 5]) cube([17, 35.6, 2.6]);
}
/* La tapa, en su sistema: fondo en z = 0, boca arriba. Cerrada va boca abajo. */
module conj_tapa(solo = false) {
    if (!solo) color("#5b6674") tapa();
    translate([0, 0, alto_tapa - placa]) { if (!solo) color("#454c57") mirror([1, 0, 0]) marco(); if (con_componentes || solo) mirror([1, 0, 0]) comp_pantalla(); }
}
module en_sitio(a) translate([0, eje_y, alto_base]) rotate([-a, 0, 0]) translate([0, -eje_y, 0]) translate([0, 0, alto_tapa]) rotate([0, 180, 0]) children();

module montada(a) {
    color("#5b6674") base();
    color("#7d8794") translate([0, 0, z_ban]) bandeja();
    if (con_componentes) comp_base();
    color("#454c57") translate([0, 0, alto_base - placa]) cubierta();
    en_sitio(a) conj_tapa();
}

module p_base() base();
module p_cubierta() rotate([180, 0, 0]) translate([0, 0, -placa]) cubierta();
module p_tapa() tapa();
module p_marco() rotate([180, 0, 0]) translate([0, 0, -placa]) marco();
module p_plantilla() rotate([180, 0, 0]) translate([0, 0, -placa]) plantilla();

if (pieza == "abierta") montada(angulo);
else if (pieza == "cerrada") montada(0);
else if (pieza == "base") p_base();
else if (pieza == "bandeja") bandeja();
else if (pieza == "v_placas") { translate([pz_x, pz_y, z_pl + 0.02]) difference() { cube([65, 30, 12]); for (x = [3.5, 61.5], y = [3.5, 26.5]) translate([x, y, -1]) cylinder(d = 2.75, h = 19); } translate([d32_x, d32_y, z_pl + 0.02]) cube([57, 25.4, 5]); }
else if (pieza == "v_bandeja") translate([0, 0, z_ban]) bandeja();
else if (pieza == "cubierta") p_cubierta();
else if (pieza == "tapa") p_tapa();
else if (pieza == "marco") p_marco();
else if (pieza == "plantilla") p_plantilla();
else if (pieza == "interior") { color("#5b6674") base(); color("#7d8794") translate([0, 0, z_ban]) bandeja(); comp_base(); }
else if (pieza == "v_altavoz") translate([alt_x - (cajita ? 17.5 : 14), alt_y - (cajita ? 12.5 : 14), alto_base - placa - alt_h - 0.05]) cube([cajita ? 35 : 28, cajita ? 25 : 28, alt_h]);
else if (pieza == "v_base") base();
else if (pieza == "c_base") comp_base();
else if (pieza == "c_tapa") en_sitio(0) conj_tapa(true);
else if (pieza == "v_tapa") en_sitio(0) { tapa(); }
else if (pieza == "v_marco") en_sitio(0) translate([0, 0, alto_tapa - placa]) mirror([1, 0, 0]) marco();
else if (pieza == "v_cubierta") translate([0, 0, alto_base - placa]) cubierta();
else { // piezas
    base(); if (con_componentes) color("#c9c9d2") translate([-bat_l/2, -bat_a/2, suelo + 0.05]) cube([bat_l, bat_a, bat_g]);
    translate([0, 0, 42]) { bandeja(); translate([0, 0, -z_ban]) difference() { comp_base(); translate([-99, -99, -1]) cube([198, 198, 10]); translate([-99, -99, z_pl + 10]) cube(198); } }
    translate([0, 0, 85]) cubierta();
    translate([115, 0, 0]) tapa();
    translate([115, 0, 45]) mirror([1, 0, 0]) { marco(); comp_pantalla(); }
}
