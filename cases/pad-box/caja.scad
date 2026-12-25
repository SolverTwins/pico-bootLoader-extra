// Caja para Waveshare RP2350-PiZero + LOLIN D32 (BlueRetro)
// Medidas de la PiZero (agujeros, puertos, microSD, botones): tomadas de la caja de
// ugufru, github.com/ugufru/xroar-waveshare-rp2350-pizero, comprobada en una placa.
// Medidas del D32: 57 x 25,4 mm; conectores medidos en una foto (+/- 0,5 mm).
//
// x: a lo largo del frontal. y: 0 en el borde de los conectores de la PiZero, hacia atras.
// z: 0 en la cara interior del suelo.
//   openscad -D 'pieza="base"' -o base.stl caja.scad     (base | tapa | montaje)
pieza = "montaje";

alto   = 28;      // altura interior: pines hacia arriba, Dupont de 14 mm y 6 mm para doblar el cable
pared  = 2.0;  suelo = 2.4;  techo = 2.0;  chaf = 1.0;
pcb    = 1.6;
$fn = 40;

/* PiZero */
pw = 65; pd = 30; pin = 3.5; ph = 4.0;           // tamano, agujeros, separadores
corte = ph + pcb;                                // la caja se parte a ras de la placa
puertos = [[12.35,12.1,3.0,15.5],[39.1,9.6,3.3,12.5],[53.6,9.6,3.3,12.5]]; // centro, ancho, alto, clavija
botones = [[41.0,21.6],[41.2,11.6]];             // RUN, BOOT
sd_cy = 16.9; sd_front = 1.5;

/* D32 */
dw = 57; dd = 25.4;
dx = 6.9; dy = 38.8; dz = 4.0;                   // esquina y altura de la placa
dtop = dz + pcb;
usb_cy = dy + dd - 5.2;                          // centro del micro USB

/* caja */
x0 = -0.4; x1 = pw + 0.4; y0 = -0.4; y1 = dy + dd + 3;
col = [[3.1,34.4],[pw-3.1,34.4]];                // tornillos de cierre
tab_h = 2.4; tab_t = 1.2; tab_c = 0.2;

module caja_r(xa,ya,xb,yb,za,zb,r=4) { translate([xa+r,ya+r,za]) linear_extrude(zb-za) offset(r) square([xb-xa-2*r,yb-ya-2*r]); }
module ext(za,zb,abajo) {                        // volumen exterior con el canto achaflanado
  hull() {
    a = abajo ? za+chaf : za; b = abajo ? zb : zb-chaf;
    caja_r(x0-pared,y0-pared,x1+pared,y1+pared,a,b);
    caja_r(x0-pared+chaf,y0-pared+chaf,x1+pared-chaf,y1+pared-chaf,za,zb,3);
  }
}
module rr(w,h,r,l) { linear_extrude(l) offset(r) square([w-2*r,h-2*r],center=true); }
module frente(x,z,w,h,r,prof,desde) translate([x,desde,z]) rotate([90,0,0]) rr(w,h,r,prof);
module lado(y,z,w,h,r,prof,desde) translate([desde,y,z]) rotate([90,0,90]) rr(w,h,r,prof);

module huecos() {                                // aberturas, comunes a las dos piezas
  for (p = puertos) {
    zc = corte + p[2]/2;
    frente(p[0],zc,p[1]+1,p[2]+1,1,pared+2,y0+1);              // el conector
    frente(p[0],zc,p[3]+0.6,7.6,2,5,y0-0.8);                   // la clavija
  }
  // microSD: rebaje para los dedos y canal que lleva la tarjeta a su zocalo
  lado(sd_cy,corte+1.8,18,7.3,1.5,5,x0-0.8-5);
  translate([x0-5,sd_cy-5.8,corte]) cube([5+sd_front-0.4-x0,11.6,1.3]);
  hull() {                                                     // boca abocinada
    translate([x0-0.8-0.01,sd_cy-7,corte]) cube([0.01,14,2.5]);
    translate([x0+0.4,sd_cy-5.8,corte]) cube([0.01,11.6,1.3]);
  }
  // micro USB del D32
  lado(usb_cy,dtop+1.35,9.4,4.4,1,pared+2,x1-1);
  lado(usb_cy,dtop+1.35,13.5,9.5,2,5,x1+0.8);
}

module base() difference() {
  union() {
    difference() { ext(-suelo,corte,true); caja_r(x0,y0,x1,y1,0,corte+1,2); }
    intersection() {
      caja_r(x0-0.5,y0-0.5,x1+0.5,y1+0.5,-0.1,corte+20,2);
      union() {
        for (x=[pin,pw-pin], y=[pin,pd-pin]) translate([x,y,-0.1]) cylinder(d=6,h=ph+0.1);
        for (c=col) translate([c[0],c[1],-0.1]) cylinder(d=7.3,h=corte+0.1);
        apoyos_d32();
      }
    }
    // pestanas que centran la tapa
    for (x=[14,42]) translate([x,y1-tab_c-tab_t,0]) cube([10,tab_t,corte+tab_h]);
    for (x=[14,42]) translate([x,y1-tab_c-0.01,0]) cube([10,tab_c+0.1,corte]);
    translate([x0+tab_c,46,0]) cube([tab_t,12,corte+tab_h]);
    translate([x0-0.1,46,0]) cube([tab_c+0.2,12,corte]);
  }
  for (x=[pin,pw-pin], y=[pin,pd-pin]) translate([x,y,-1.4]) cylinder(d=2.2,h=20);
  for (c=col) translate([c[0],c[1],0]) {                       // M2.5x12 desde abajo
    translate([0,0,-suelo-1]) cylinder(d=2.9,h=40);
    translate([0,0,-suelo-1]) cylinder(d=5.4,h=suelo+1);
    cylinder(d1=5.4,d2=2.9,h=1.25);
  }
  huecos();
  for (i=[0:8]) translate([13+i*4.8,6,-suelo-1]) ranura(17);
  for (i=[0:8]) translate([16+i*4.8,43,-suelo-1]) ranura(17);
}
module ranura(l) hull() { translate([0,0.8,0]) cylinder(d=1.6,h=30,$fn=16); translate([0,l-0.8,0]) cylinder(d=1.6,h=30,$fn=16); }

module apoyos_d32() {
  h = 0.3;
  // repisas en el centro de los lados cortos: a los lados estan los pines
  translate([dx-h-1.6,dy+5,-0.1]) cube([1.6+h+2.6,dd-10,dz+0.1]);
  translate([dx-h-1.6,dy+5,-0.1]) cube([1.6,dd-10,dtop-0.2]);
  translate([dx+dw-3,dy+9.5,-0.1]) cube([3+h+1.2,6,dz+0.1]);
  translate([dx+dw+h,dy+9.5,-0.1]) cube([1.2,6,dtop-0.2]);
  // topes laterales
  for (x=[dx+0.5,dx+dw-16.5]) {
    translate([x,dy-h-1.8,-0.1]) cube([9,1.8,dtop+0.1]);
    translate([x,dy+dd+h,-0.1]) cube([9,1.8,dtop+0.1]);
  }
}

module tapa() difference() {
  union() {
    difference() { ext(corte,alto+techo,false); caja_r(x0,y0,x1,y1,corte-1,alto,2); }
    intersection() {
      caja_r(x0-0.5,y0-0.5,x1+0.5,y1+0.5,corte,alto+0.5,2);
      union() {
        for (c=col) {
          translate([c[0],c[1],corte+0.1]) cylinder(d=7,h=alto);
          translate([c[0]<30?x0-1:c[0],c[1]-3.5,corte+0.1]) cube([c[0]<30?c[0]-x0+1:x1+1-c[0],7,alto]);
        }
        translate([x0-0.5,sd_cy-7.8,corte+0.15]) cube([sd_front-0.4-x0+0.5,15.6,2.8]);  // guia microSD
        for (b=botones) translate([b[0],b[1],corte+5.5]) cylinder(d=5,h=alto);           // tubos RUN y BOOT
        translate([dx-0.4,dy+7.7,dtop+0.8+0.5]) cube([4,10,alto]);                        // sujetan el D32
        translate([dx+dw-4.5,usb_cy-3,dtop+3.0]) cube([4.5+x1+0.5-dx-dw,6,alto]);
      }
    }
  }
  for (c=col) translate([c[0],c[1],corte-1]) cylinder(d=2.2,h=9.5);
  for (b=botones) translate([b[0],b[1],0]) { cylinder(d=2.8,h=60); translate([0,0,alto+techo-0.8]) cylinder(d1=2.8,d2=4.6,h=0.9); }
  huecos();
  // sitio para el conector de bateria de la PiZero
  translate([x1-1,13.5,corte-1]) cube([2.2,11,9]);
  for (i=[0:4]) translate([10+i*4.8,5,alto-1]) ranura(20);
  for (i=[0:7]) translate([16+i*4.8,43,alto-1]) ranura(17);
}

/* placas de mentira, para comprobar */
module pizero() {
  difference() { translate([0,0,ph]) cube([pw,pd,pcb]); for (x=[pin,pw-pin], y=[pin,pd-pin]) translate([x,y,0]) cylinder(d=3,h=20); }
  for (i=[0:2]) { p=puertos[i]; translate([p[0]-p[1]/2,0,corte]) cube([p[1],7.5,p[2]]); }
  translate([sd_front,sd_cy-5.97,corte]) cube([11.55,11.95,1.32]);
  translate([sd_front-3.9,sd_cy-5.5,corte+0.1]) cube([5,11,1]);
  translate([7.2,24.2,corte]) cube([50.8,5.1,2.5]);
  for (i=[0:19], j=[0,1]) translate([8.4+i*2.54,25.5+j*2.54,ph-1.5]) cube([0.64,0.64,pcb+1.5+8.34]);
  translate([58.5,14.4,corte]) cube([pw-58.5+0.8,9.2,6]);
  for (b=botones) translate([b[0]-2,b[1]-3,corte]) { cube([4,6,3]); translate([2,3,0]) cylinder(d=2.4,h=4.8); }
}
module dupont() {   // en todos los pines, con 4 mm de cable
  for (i=[0:19], j=[0,1]) translate([7.4+i*2.54,24.5+j*2.54,corte+2.5]) cube([2.5,2.5,18]);
  for (i=[0:15], y=[0.02,dd-2.52]) translate([dx+1.85+i*2.54,dy+y,dtop+2.5]) cube([2.5,2.5,18]);
}
module d32() translate([dx,dy,dz]) {
  cube([dw,dd,pcb]);
  translate([-0.8,dd-21.6,pcb]) cube([25.5,17.8,0.8]);  translate([5.5,dd-21,pcb]) cube([17.6,16,3.2]);
  translate([dw-5,dd-5.2-3.8,pcb]) cube([6.3,7.6,2.7]);
  translate([dw-9.5,1.2,pcb]) cube([9.9,9.3,6]);
  for (y=[0,dd-2.54]) { translate([1.8,y,pcb]) cube([40.6,2.54,2.5]);
    for (i=[0:15]) translate([2.8+i*2.54,y+0.95,-2]) cube([0.64,0.64,2+pcb+8.5]); }
}

if (pieza=="base") translate([0,0,suelo]) base();
if (pieza=="tapa") translate([0,y1,alto+techo]) rotate([180,0,0]) tapa();
if (pieza=="placas") { pizero(); d32(); }
if (pieza=="pizero") pizero();
if (pieza=="d32") d32();
if (pieza=="dupont") dupont();
if (pieza=="base_m") base();
if (pieza=="tapa_m") tapa();
if (pieza=="montaje") { base(); color("steelblue") pizero(); color("#333") d32(); %tapa(); }
