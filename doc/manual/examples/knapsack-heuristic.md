# Solving the knapsack problem

CMPL can be used as a heuristic solver for knapsack problems.

The idea of the following models is to evaluate each item using the relation between the value and weight per item. The knapsack will be filled with the items sorted in descending order until the capacity limit or the minimum value is reached. Using the data from the examples in section 2.4.1.5 a CMPL model to maximize the total sales relative to capacity can be formulated as follows.

`Model 1: maximize the total sales knapsack-max-heuristic.cmpl`

```cmpl
%include knapsack-data.cmpl

#calculating the relative value of each box
{j in boxes: val[j]:= p[j]/w[j]; }

sumSales:=0;
sumWeight:=0;
#initial solution
x[]:=(0,0,0,0,0,0,0,0,0,0);

{ i in boxes:
    maxVal:=max(val[]);
    {j in boxes:
        { maxVal=val[j] :
            { sumWeight+w[j] <= maxWeight:
                x[j]:=1;
                sumSales:=sumSales + p[j];
                sumWeight:=sumWeight + w[j];
            }
            val[j]:=0;
            break j;
        }
    }
}

echo("Solution found");
echo("Optimal total sales: ", sumSales);
echo("Total weight : " ,sumWeight);
{j in boxes: echo( "x_"+ j + ": " + x[j]); }
```

Solution:

```text
Solution found
Optimal total sales:  690
Total weight :  57
x_1: 1
x_2: 1
x_3: 0
x_4: 1
x_5: 0
x_6: 1
x_7: 1
x_8: 0
x_9: 1
x_10: 1
```

This solution is of course worse than the optimal solution in section 2.4.1.5 , but it is a feasible solution.

`Model 2: minimize the total weight knapsack-min-heuristic.cmpl`

```cmpl
%include knapsack-data.cmpl

#calculating the relative value of each box
{j in boxes: val[j]:= w[j]/p[j]; }

M:=10000;
sumSales:=0;
sumWeight:=0;
#initial solution
x[]:=(0,0,0,0,0,0,0,0,0,0);
{sumSales < minSales:
    maxVal:=min(val[]);
    {j in boxes:
        { maxVal=val[j] :
            { sumSales < minSales:
                x[j]:=1;
                sumSales:=sumSales + p[j];
                sumWeight:=sumWeight + w[j];
            }

            val[j]:=M;
            break j;
        }
    }
    repeat;
}
echo( "Solution found");
echo( "Optimal total weight : " + sumWeight);
echo( "Total sales: "+ sumSales);
{j in boxes: echo( "x_"+ j + ": " + x[j]); }
```

Solution:

```text
Solution found
Optimal total weight : 47
Total sales: 630
x_1: 1
x_2: 1
x_3: 0
x_4: 1
x_5: 0
x_6: 0
x_7: 0
x_8: 0
x_9: 1
x_10: 1
```

This solution is identical to the optimal solution in section 2.4.1.5 .
