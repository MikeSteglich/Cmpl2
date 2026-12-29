# Knapsack heuristic

CMPL code can also contain the whole solution procedure. This example solves the [knapsack problem](knapsack.md) heuristically, without a solver.

The idea of the following models is to evaluate each item using the relation between the value and weight per item. The knapsack will be filled with the items sorted in descending order until the capacity limit or the minimum value is reached. The models use the data file of the knapsack problem:

```cdat file=knapsack-data.cdat
boxes set < 1..10 >
w[boxes] < 10 5 8 11 12 4 6 9 10 11 >
p[boxes] < 100 80 50 150 55 20 40 50 200 100 >
maxWeight < 60 >
minSales < 600 >
```

## Model 1: maximise the total sales

```cmpl file=knapsack-max-heuristic.cmpl
%data knapsack-data.cdat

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
echo("Total sales: " + sumSales);
echo("Total weight: " + sumWeight);
{j in boxes: echo( "x_"+ j + ": " + x[j]); }
```

Solution:

```text output=knapsack-max-heuristic.cmpl
Solution found
Total sales: 690
Total weight: 57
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

This solution is feasible, but worse than the optimal solution with total sales of 700.

## Model 2: minimise the total weight

```cmpl file=knapsack-min-heuristic.cmpl
%data knapsack-data.cdat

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
echo( "Total weight: " + sumWeight);
echo( "Total sales: "+ sumSales);
{j in boxes: echo( "x_"+ j + ": " + x[j]); }
```

Solution:

```text output=knapsack-min-heuristic.cmpl
Solution found
Total weight: 47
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

This solution is identical to the optimal solution.
