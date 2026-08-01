import sys
def main():
    if len(sys.argv) <=1 :
        print("wrong command format, need to use this format: python3 compiler.py <filename.s>")
        sys.exit(1)
    filename = sys.argv[1]
    
    with open(filename, 'r') as file:
        lines = file.readlines()
    mem_idx = {} # maps memory labels[like 'A'] to their index in the memory array
    branch_idx = {} # maps the branch labels[like 'loop'] to their idx 
    
    cleaned_lines = []
    curr_pc = 0
    current_mem_addr = 0
    
    for line in lines: # identify & index labels
        line = line.split('#')[0].strip()
        if not line: #empty line
            continue
        if line.startswith('.') and ':' in line: # .Mem_Label: v1, v2, ..
            segments = line.split(':')
            mem_label = segments[0][1:].strip() # Extracts Mem_Label from .Mem_Label
            vals = segments[1].split()
            
            mem_idx[mem_label] = current_mem_addr
            current_mem_addr += len(vals) # these many inidces are occupied by the mem_label now!
            cleaned_lines.append(line)
            
        elif not line.startswith('.') and ':' in line: # Branch_Label:
            branch_label = line.split(':')[0].strip()
            branch_idx[branch_label] = curr_pc 
            # no need to add this to the cleaned file as 'branch_label: ' line doesnt carry any semnatic meaning
        
        else:
            cleaned_lines.append((curr_pc,line))
            curr_pc+=1
        
            
    final_output = []
    
    for line in cleaned_lines: # replace all labels with numbers[which are basically their indices!]
        if isinstance(line, str): #ie, if line is a string
                final_output.append(line) # no need to change/use pc here
        else:
            pc, instr = line
            for branch_label, target_pc in branch_idx.items():
                if instr.endswith(' ' + branch_label): # adding space before branch label ensure that another label whose suffix is branch_label doesnt get selected!
                    offset = target_pc - pc
                    instr = instr[:len(instr) - len(branch_label)] + str(offset) # replace branch label by its offset[wrt curr pc]
            
            for mem_label, mem_addr in mem_idx.items(): # replace memory labels with the actual indices
                req_str = f" {mem_label}("
                subst_str = f" {mem_addr}(" # replaces the req_str
                if req_str in instr:
                    instr = instr.replace(req_str,subst_str)
            final_output.append(instr)
    
    with open(filename, 'w') as file:
        for line in final_output:
            file.write(line + '\n')
            
if __name__ == "__main__":
    main()  