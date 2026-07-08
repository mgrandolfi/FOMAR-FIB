#include "colors"
#include "textures_pedra"


/*{{{ camera, llum, fons */

#include "colors"

light_source { <-25000,100,2000>, 1.5}

light_source { <0,5000,2000>, 1.5}

camera {
  location  <20, 30 , 44>
  right -4/3*x
  angle 6
  look_at   <0,0.5,0>
}
background{rgb .02}

 plane { <0, 1, 0>, -0.5     // normal, displacement
    pigment {
      checker color White, color Gray
    }
  }


/*}}}*/

/*{{{ Definicio de sistema de referencia*/
#declare SRef=

   union{
         cylinder{<0, 0, 0>, <1.50, 0, 0>, .025 texture { pigment { color Red   } } }
   //    cylinder{<0, 0, 0>, <0, 1.40, 0>, .025 texture { pigment { color Green } } }
         cylinder{<0, 0, 0>, <0, 0, 1.50>, .025 texture { pigment { color Blue  } } }
        }

/*}}}*/


/*{{{ Animation parameters: home -> target config (phi1=30, phi2=45, phi3=60) */

// Constant D-H twists/lengths/offsets
#declare Alfa0 = 0.0;
#declare A0    = 0.0;
#declare D1    = 0.0;
#declare Alfa1 = 90.0;
#declare A1    = 1.5;
#declare D2    = 0.0;
#declare Alfa2 = 0.0;
#declare A2    = 1.5;
#declare D3    = 0.0;

// Target joint angles (degrees)
#declare Phi1_target = 30.0;
#declare Phi2_target = 45.0;
#declare Phi3_target = 60.0;

// Linear interpolation: home (clock=0) -> target (clock=1)
#declare Fi1 = clock * Phi1_target;
#declare Fi2 = clock * Phi2_target;
#declare Fi3 = clock * Phi3_target;

/*}}}*/


/*{{{ Definicio de l'element 1 */

#declare Gruix=0.08;

#declare Element1=

   union{
         cylinder{  <  0, 0, 0>, <1.5, 0, 0>, Gruix texture { T_Stone1 } }

         cylinder{  <0, 0, -0.5>,   <0, 0, 0.5>, 1.2*Gruix texture { T_Stone1 } }
        }

/*}}}*/
/*{{{ Definicio de l'element 2 */

#declare Element2=

   union{
         cylinder{  <  0, 0, 0>, <1.5, 0, 0>, Gruix texture { T_Stone1 } }

         cylinder{<0, 0, -Gruix>, <0, 0, Gruix>, 1.2*Gruix  texture { T_Stone1 } }
        }

/*}}}*/
/*{{{ Definicio de l'element 3 */

#declare Element3=

   union{

         cylinder{ <  0, 0, 0>, <1.5, 0, 0>, Gruix  }
         cone    { < 1.5, 0, 0 >   , Gruix
                  <  1.5+0.75*Gruix,0,0> , 0
                 }
         cylinder{<0, 0, -Gruix>, <0, 0, Gruix>, 1.2*Gruix }
         texture { T_Stone1 }

        }

/*}}}*/


/*{{{ Escena */
// Escena

// Base:
object {SRef


        rotate -90*z
        rotate -90*x
       }



// Sistema 1:

object { SRef

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }

object { Element1

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }

// Sistema 2:

object { SRef
           rotate      Fi2*z
           translate    D2*z
           rotate    Alfa1*x
           translate    A1*x

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }


object { Element2
           rotate      Fi2*z
           translate    D2*z
           rotate    Alfa1*x
           translate    A1*x

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }

// Sistema 3:

object { SRef
           rotate      Fi3*z
           translate    D3*z
           rotate    Alfa2*x
           translate    A2*x

           rotate      Fi2*z
           translate    D2*z
           rotate    Alfa1*x
           translate    A1*x

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }


object { Element3
           rotate      Fi3*z
           translate    D3*z
           rotate    Alfa2*x
           translate    A2*x

           rotate      Fi2*z
           translate    D2*z
           rotate    Alfa1*x
           translate    A1*x

           rotate      Fi1*z
           translate    D1*z
           rotate    Alfa0*x
           translate    A0*x


         rotate -90*z
         rotate -90*x
       }


// Objectiu (sphere at the target position throughout the animation):

#declare Px = 1.8007;
#declare Py = 1.0396;
#declare Pz = 2.8573;

  sphere { <Px, Py, Pz>, 0.3 texture { T_Stone1 }

         rotate -90*z
         rotate -90*x
         }


/*}}}*/

// END
