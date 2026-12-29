# Finding the maximum of a concave function using the bisection method

The bisection method is one of the methods for finding the maximum of a concave function (Hillier and Lieberman 2010, p. 554f.). The following CMPL programme finds the maximum of $f(x) = 12x - 3x^{4} - 2x^{6}$:

```cmpl file=bisection.cmpl
#distance epsilon
e:=0.00001;
#initial solution
xl:= 0;
xo:= 2;
xn:= (xl+xo)/2;

{ (xo-xl) > e :
    fd:= 12 - 12 * xn^3 - 12 * xn^5;
    { fd >= 0 : xl:=xn; |
      fd <= 0 : xo:=xn ;}
    xn:= (xl+xo)/2;

    fx := 12 * xn -3 * xn^4 - 2 * xn^6;

    echo( "f'(xn): " + fd + " xl: " + xl +
            " xo: " + xo + " xn: " + xn +
            " f(xn): " + fx);

    repeat;
}

echo("Solution found");
echo( "x: "+ xn);
echo( "function value: " + (12 * xn -3 * xn^4 - 2 * xn^6));
```

Solution:

```text output=bisection.cmpl
f'(xn): -12 xl: 0 xo: 1 xn: 0.5 f(xn): 5.78125
f'(xn): 10.125 xl: 0.5 xo: 1 xn: 0.75 f(xn): 7.69482
f'(xn): 4.08984 xl: 0.75 xo: 1 xn: 0.875 f(xn): 7.84386
f'(xn): -2.19397 xl: 0.75 xo: 0.875 xn: 0.8125 f(xn): 7.86718
f'(xn): 1.31437 xl: 0.8125 xo: 0.875 xn: 0.84375 f(xn): 7.88291
f'(xn): -0.339699 xl: 0.8125 xo: 0.84375 xn: 0.828125 f(xn): 7.8815
f'(xn): 0.511253 xl: 0.828125 xo: 0.84375 xn: 0.835938 f(xn): 7.88387
f'(xn): 0.0918924 xl: 0.835938 xo: 0.84375 xn: 0.839844 f(xn): 7.88381
f'(xn): -0.122357 xl: 0.835938 xo: 0.839844 xn: 0.837891 f(xn): 7.88394
f'(xn): -0.0148481 xl: 0.835938 xo: 0.837891 xn: 0.836914 f(xn): 7.88393
f'(xn): 0.038618 xl: 0.836914 xo: 0.837891 xn: 0.837402 f(xn): 7.88394
f'(xn): 0.0119089 xl: 0.837402 xo: 0.837891 xn: 0.837646 f(xn): 7.88395
f'(xn): -0.00146357 xl: 0.837402 xo: 0.837646 xn: 0.837524 f(xn): 7.88395
f'(xn): 0.00522419 xl: 0.837524 xo: 0.837646 xn: 0.837585 f(xn): 7.88395
f'(xn): 0.00188068 xl: 0.837585 xo: 0.837646 xn: 0.837616 f(xn): 7.88395
f'(xn): 0.000208652 xl: 0.837616 xo: 0.837646 xn: 0.837631 f(xn): 7.88395
f'(xn): -0.000627434 xl: 0.837616 xo: 0.837631 xn: 0.837624 f(xn): 7.88395
f'(xn): -0.000209385 xl: 0.837616 xo: 0.837624 xn: 0.83762 f(xn): 7.88395
Solution found
x: 0.83762
function value: 7.88395
```

The same problem can be solved as a [nonlinear model](../08-nonlinear.md):

```cmpl file=bisection-nl.cmpl objective=7.88395
var:
    x: real[0..2];

obj:
    12*x - 3*x^4 - 2*x^6 -> max;
```
