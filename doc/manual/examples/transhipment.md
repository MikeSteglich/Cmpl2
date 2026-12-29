# Transhipment problem

Logistical networks (e.g. distribution networks) often contain so called transhipment nodes in addition to sources and destinations. A transhipment node has to assemble or divide the incoming shipments into the outgoing shipments. That means the incoming quantity has to be equal to the outgoing quantity. A transhipment model is intended to organise an optimal supply of a homogeneous good between a set of sources (origins, suppliers), a set of transhipment nodes and a set of sinks (destinations, customers) in order to minimise the total transportation cost (or distances, times, etc.).

In this example, a transport plan between three plants, two warehouses and four distribution centres is to be determined in order to minimise the total transport costs. The unit transport costs are shown in the table. The capacity of each possible road (edge) is restricted to 500 units due to the vehicle pool.

| Unit transport costs | W1 | W2 | | D1 | D2 | D3 | D4 |
|---|---:|---:|---|---:|---:|---:|---:|
| **P1** | 50 | 60 | **W1** | 20 | 10 | 30 | 40 |
| **P2** | 40 | 50 | **W2** | 70 | 30 | 30 | 50 |
| **P3** | 70 | 30 | | | | | |

The plants can supply 400, 500 and 600 units, the distribution centres need 350, 450, 500 and 200 units. The warehouses can handle 800 and 750 units.

The first step is to define the data of the problem in the CmplData file `transhipment.cdat`. Please note that the transhipment nodes W1 and W2 have to be split (W1a, W1b, W2a, W2b) due to their capacities and the fact that the min-cost flow model does not allow capacities for nodes. Therefore, each transhipment node must be split into two, with a cost-free edge connecting the two. The maximum flow on such an edge equals the capacity of the transhipment node. Consequently, the definition of the 2-tuple set edges also contains these two auxiliary edges W1a to W1b and W2a to W2b in addition to the normal edges.

```cdat file=transhipment.cdat
nodes set  < P1 P2 P3 W1a W2a W1b W2b D1 D2 D3 D4 >

edges set[2] <
P1 W1a
P1 W2a
P2 W1a
P2 W2a
P3 W1a
P3 W2a
W1a W1b
W1b D1
W1b D2
W1b D3
W1b D4
W2a W2b
W2b D1
W2b D2
W2b D3
W2b D4
>

#supplies of the nodes
s[nodes] = 0 indices <
P1 400
P2 500
P3 600
>

#demand of the nodes
d[nodes] = 0 indices <
D1 350
D2 450
D3 500
D4 200
>

#unit transport costs per edge
c[edges] = 0 indices <
P1 W1a 50
P1 W2a 60
P2 W1a 40
P2 W2a 50
P3 W1a 70
P3 W2a 30
W1b D1 20
W1b D2 10
W1b D3 30
W1b D4 40
W2b D1 70
W2b D2 30
W2b D3 30
W2b D4 50
>

#max flow on the edges
maxCap[edges] = 500 indices <
W1a W1b 800.0
W2a W2b 750.0
>
```

The supply vector `s` contains a supply greater than zero only for the sources. Therefore, the definition of this vector starts with a default value equal to zero (`s[nodes] = 0`). All other values have to be indicated by their index (keyword `indices`). Each entry starts with the index of the node followed by its supply. All other arrays are specified in this way. In particular, the default value of the vector `maxCap` for the maximum flow of all edges is equal to 500, which corresponds to the capacity of the vehicle used. Only the edges between the split transhipment nodes have a different upper bound due to the capacities of the warehouses.

The CMPL file `transhipment.cmpl` reads this CmplData file with the header entry `%data` in the first line of the following listing:

```cmpl file=transhipment.cmpl objective=100500
%data : nodes set, s[nodes], d[nodes], edges set[2], c[edges], maxCap[edges]

var:
    { [i,j] in edges: x[i,j] : real[0..maxCap[i, j]];  }

obj:
    costs: sum { [i,j] in edges: c[i,j] * x[i,j] } ->min;

con:
    { i in nodes :
          netFlow[i]:      sum{ j in edges *> [i,*] : x[i,j] } -
                    sum{ j in edges *> [*,i] : x[j,i] } = s[i] - d[i];
    }
```

The variables of the model are organised in an array `x` which is defined by using the 2-tuple set `edges`. They are all non-negative continuous variables with an upper bound defined in the vector `maxCap`. These variables are the flows of the uniform good on the edges. An objective function costs to be minimised is defined in the objective section as the sum over all edges of the product of the unit transport costs `c[i,j]` and the flow `x[i,j]` on the edge. For all nodes, a flow balance constraint `netFlow[i]` has to be created in which the difference of the outgoing and incoming flow on the left-hand side must be equal to the difference of the supply `s[i]` and the demand `d[i]` of this node on the right-hand side.

After running this problem, the following solution can be found.

```text output=transhipment.cmpl
---------------------------------------------------------------------------------------------------------
Problem              transhipment.cmpl
Nr. of variables     16
Nr. of constraints   11
Objective name       costs
Solver name          HIGHS
Display variables    (all)
Display constraints  (all)
---------------------------------------------------------------------------------------------------------

Objective status     OPTIMAL
Objective value      100500 (min!)

Variables
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
x[P1,W1a]               C                 400                   0                 500                   0
x[P1,W2a]               C                   0                   0                 500                   0
x[P2,W1a]               C                 300                   0                 500                   0
x[P2,W2a]               C                 200                   0                 500                   0
x[P3,W1a]               C                 100                   0                 500                   0
x[P3,W2a]               C                 500                   0                 500                 -50
x[W1a,W1b]              C                 800                   0                 800                 -20
x[W2a,W2b]              C                 700                   0                 750                   0
x[W1b,D1]               C                 350                   0                 500                   0
x[W1b,D2]               C                 450                   0                 500                   0
x[W1b,D3]               C                   0                   0                 500                   0
x[W1b,D4]               C                   0                   0                 500                   0
x[W2b,D1]               C                   0                   0                 500                  40
x[W2b,D2]               C                   0                   0                 500                  10
x[W2b,D3]               C                 500                   0                 500                 -10
x[W2b,D4]               C                 200                   0                 500                   0
---------------------------------------------------------------------------------------------------------

Constraints
Name                 Type            Activity         Lower bound         Upper bound            Marginal
---------------------------------------------------------------------------------------------------------
netFlow[P1]             E                 400                 400                 400                  60
netFlow[P2]             E                 500                 500                 500                  50
netFlow[P3]             E                 600                 600                 600                  80
netFlow[W1a]            E                   0                   0                   0                  10
netFlow[W2a]            E                   0                   0                   0                   0
netFlow[W1b]            E                   0                   0                   0                 -10
netFlow[W2b]            E                   0                   0                   0                   0
netFlow[D1]             E                -350                -350                -350                 -30
netFlow[D2]             E                -450                -450                -450                 -20
netFlow[D3]             E                -500                -500                -500                 -40
netFlow[D4]             E                -200                -200                -200                 -50
---------------------------------------------------------------------------------------------------------
```
