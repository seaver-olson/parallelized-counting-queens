// Shared N-Queens search for the serial and parallel programs.
#ifndef NQUEENS_SOLVE_H
#define NQUEENS_SOLVE_H

unsigned long long solve(unsigned remaining, unsigned left, unsigned right)
{
    while (1){ // wrapped in while so continue can be used to avoid recursion
        unsigned available = remaining & ~(left | right); //cols not attacked by diagonals and unused
        unsigned rest = remaining & (remaining - 1);//clear lowest set bit by subtracting 1 and ANDing res so only unaffected bits remain
        
        if (!rest) return available != 0; //last col case, if available, count 1
        if (!available) return 0;

        /*i love this: get diagonals, combine them then flip it so I get the legal squares,
        then AND with remaining to get legal unused squares*/
        unsigned next = remaining & ~((left << 1) | (right >> 1));
        if (!next) return 0; //next row has no legal moves

        unsigned restrest = rest & (rest - 1);//clear new lowest set bit
        if (!restrest) {
            unsigned queen1 = remaining ^ rest;
            unsigned queen2 = rest;
            if ((queen1 << 1) == queen2) return 0; //if they are adjacent, no legal sol
            return ((available & queen1) && (next & queen2)) + ((available & queen2) && (next & queen1)); //count 1 if both queens can be placed legally
        }
        if (!(next & (next - 1))) {
            available &= ~(next | (next << 1) | (next >> 1)); //checks if next row has only one legal square
            if (!available) return 0;
        }

        //at least three queens remain, if future row is impossible terminate
        if (!(remaining & ~((left << 2) | (right >> 2)))) return 0;

        if ((restrest & (restrest - 1))){
            if (!(remaining & ~((left << 3) | (right >> 3)))) return 0;
        }

        if (!(available & (available - 1u))) {
            remaining ^= available;
            left = (left | available) << 1;
            right = (right | available) >> 1;
            continue;
        }

        unsigned long long count = 0;// set high for future counts

        while (available) {
            unsigned queen = available & -available; //get lowest set bit
            available &= available - 1;
            count += solve(remaining ^ queen, (left | queen) << 1, (right | queen) >> 1);//recur magic
        }

        return count;
    }
}

#endif
